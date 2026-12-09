#!/usr/bin/env python3
"""End-to-end tests. No network, no real-market claims."""
import csv, json, math, subprocess, sys, tempfile, shutil
from pathlib import Path
from datetime import date
exe=Path(sys.argv[1]).resolve();root=Path(sys.argv[2]).resolve()
passed=[]
def check(name,test):
    if not test: raise AssertionError(name)
    passed.append(name); print('PASS',name,flush=True)
def read(p):return json.loads(p.read_text())
def write(p,x):p.write_text(json.dumps(x,indent=2));return p
def table(p):
    with p.open() as f:return list(csv.DictReader(f))
def summary(p):return dict(line.rstrip().split('=',1) for line in (p/'summary.txt').read_text().splitlines())
def near(a,b,tol=.02):return abs(float(a)-float(b))<=tol
def run(cmd,market,trade,out,extra=(),fail=None):
    args=[str(exe),cmd,'--market',str(market),'--out',str(out)]
    if trade:args+=['--trade',str(trade)]
    args+=list(extra);res=subprocess.run(args,text=True,capture_output=True)
    if fail:
        check(f'error: {fail}',res.returncode!=0 and fail in res.stderr);return
    if res.returncode:raise RuntimeError(' '.join(args)+'\n'+res.stderr)
    return summary(out) if cmd in ('price','risk','scenario') else None
with tempfile.TemporaryDirectory() as temp:
    tmp=Path(temp);market=root/'data/usd/market.json';trade=root/'trades/mtm_usd.json';base=run('price',market,trade,tmp/'base');p=float(base['npv_dirty']);ref=read(root/'reference/flat_reference.json')
    check('independent flat-curve reference NPV',near(p,ref['npv'],.01));check('independent fair spread',near(base['fair_spread_leg0_bps'],ref['fair_bps'],1e-5));
    cals=table(tmp/'base/calibration.csv');check('all 38 USD quote calibrations',len(cals)==38 and all(abs(float(r['error']))<({'BPS':1e-4,'PIPS':1e-4,'DECIMAL':1e-8}[r['unit']]) for r in cals))
    nodes=table(tmp/'base/curves.csv');check('recovered independent flat rates',all(near(r['zero_cc_act365f'],{'D.EUR.EUR':.022,'D.USD.USD':.041,'D.EUR.USD':.025,'P.EUR.EURIBOR3M':.03}[r['curve']],1e-7) for r in nodes))
    flows=table(tmp/'base/cashflows.csv');check('PV sum',near(sum(float(x['pv_reporting']) for x in flows),p,1e-5));check('USD and EUR principal conservation',all(abs(sum(float(x['signed_amount']) for x in flows if x['currency']==c and x['type'] in ('INITIAL','RESET','FINAL','AMORTIZATION')))<1e-6 for c in ['EUR','USD']))
    check('initial exchange cancellation',abs(sum(float(x['pv_reporting']) for x in flows if x['type']=='INITIAL'))<1e-6)
    check('FX notional identity',all(near(float(x['notional']),1e7*float(x['reset_fx_quote_per_base']),1e-6) for x in flows if x['currency']=='USD'))
    check('summary reports both pair currencies and reconciles local leg PVs',
          near(base['npv_dirty_USD'], p, 1e-6)
          and near(float(base['npv_dirty_EUR']) * float(base['same_day_fx']), p, 1e-6)
          and near(float(base['leg0_pv_local']) * float(base['same_day_fx'])
                   + float(base['leg1_pv_local']), p, 1e-6))
    check('contract spreads and fair-spread reference leg are reported',
          near(base['contractual_spread_leg0_bps'], -25, 1e-10)
          and near(base['contractual_spread_leg1_bps'], 0, 1e-10)
          and base['fair_spread_reference_leg'] == '0')
    check('signed linear spread annuities reconcile to contractual PV01',
          float(base['signed_spread_annuity_leg0']) > 0
          and float(base['signed_spread_annuity_leg1']) < 0
          and all(near(float(base[f'signed_spread_annuity_leg{i}']) / 1e4,
                       base[f'spread_pv01_leg{i}'], 1e-9) for i in range(2)))
    t=read(trade)
    def variant(name,x,extra=(),m=market,fail=None):return run('price',m,write(tmp/(name+'.json'),x),tmp/name,extra,fail)
    a=read(trade);a['legs'][0]['direction']='PAY';a['legs'][1]['direction']='RECEIVE';check('opposite trade',near(variant('opposite',a)['npv_dirty'],-p,1e-6))
    a=read(trade)
    for l in a['legs']:l['notional']*=2
    check('double notional',near(variant('double',a)['npv_dirty'],2*p,1e-5))
    a=read(trade);a['legs'][0]['spread']=float(base['fair_spread_leg0_bps'])/1e4;check('fair spread reprices at par',abs(float(variant('par',a)['npv_dirty']))<.01)
    a=read(trade);a['reporting']='EUR';check('reporting currency conversion',near(float(variant('reportEUR',a)['npv_dirty'])*float(base['same_day_fx']),p,1e-5))
    for name in ['reverse_reset','constant','seasoned','fixed_term','amortizing','rfr_shift']:
        o=tmp/name;s=run('price',market,root/'trades'/f'{name}.json',o);check(f'{name} finite',math.isfinite(float(s['npv_dirty'])))
        f=table(o/'cashflows.csv')
        if name=='reverse_reset':check('inverse reset identity',all(near(float(x['notional']),1.1e7/float(x['reset_fx_quote_per_base']),1e-5) for x in f if x['currency']=='EUR'))
        if name=='constant':check('constant notional no FX resets',not any(x['type']=='RESET' for x in f))
        if name=='seasoned':check('seasoned excludes settled principal and keeps agreed notional',not any(x['type']=='INITIAL' for x in f) and any(x['currency']=='USD' and near(x['notional'],1.08e7) for x in f));
        if name=='amortizing':check('amortization applied',any(x['type']=='AMORTIZATION' and near(x['notional'],8e6) for x in f))
        if name=='rfr_shift':
            check('compounded spread reports PV01 without a constant annuity',
                  s['signed_spread_annuity_leg0'] == 'undefined'
                  and math.isfinite(float(s['spread_pv01_leg0'])))
            a=read(root/'trades/rfr_shift.json');a['legs'][0]['spread']=float(s['fair_spread_leg0_bps'])/1e4;check('nonlinear spread root',abs(float(variant('nonlinear_par',a)['npv_dirty']))<.01)
    e=run('price',root/'data/eur/market.json',root/'trades/mtm_eur.json',tmp/'eur');check('EUR collateral and reverse reset',math.isfinite(float(e['npv_dirty'])))
    a=read(trade);a['reset']['currency']='NONE';a['start']='2026-11-26';a['end']='2027-02-26';a['legs'][0]['type']='FIXED';a['legs'][1]['type']='FIXED';a['legs'][0]['fixed_rate']=.03;a['legs'][1]['fixed_rate']=.04
    for l in a['legs']:l.pop('index',None);l.pop('projection',None);l['spread']=0;l['payment_lag']=0
    s=variant('one_period',a,extra=['--include-today','true']);f=table(tmp/'one_period/cashflows.csv');check('one-period fixed coupon amount',all(near(x['signed_amount'],(1 if x['leg']=='0' else -1)*float(x['notional'])*(date.fromisoformat(x['accrual_end'])-date.fromisoformat(x['accrual_start'])).days/360*(.03 if x['leg']=='0' else .04),1e-7) for x in f if x['type']=='FIXED_COUPON'))
    s2=variant('exclude_today',a);init=sum(float(x['pv_reporting']) for x in f if x['type']=='INITIAL');check('today flow inclusion rule',near(float(s['npv_dirty'])-float(s2['npv_dirty']),init,1e-6))
    a=read(trade);a['start']='2021-01-04';a['end']='2024-01-04';check('matured trade no old fixing requirement',near(variant('matured',a)['npv_dirty'],0,1e-10))
    a=read(trade);a['end']='2040-11-30';variant('beyond',a,fail='Curve coverage exceeded')
    a=read(trade);a['legs'][0]['spred']=.01;variant('typo',a,fail='Unknown field leg.spred')
    a=read(trade);a['legs'][0]['payment_lag']='bad';variant('bad_lag',a,fail='conversion of data to type')
    a=read(trade);a['collateral']='EUR';variant('wrong_csa',a,fail='Trade CSA mismatch')
    a=read(trade);a['reset']['initial_method']='EXPLICIT';a['reset']['initial_fx']=0;variant('bad_fx',a,fail='Explicit initial FX must be positive')
    a=read(trade);a['legs'][0]['notional']=0;a['legs'][1]['notional']=0;check('zero notional',near(variant('zero',a)['npv_dirty'],0,1e-10))
    # A disabled exchange must not bring an otherwise settled FX-reset leg back into valuation.
    a = read(trade)
    a['start'], a['end'] = '2026-08-25', '2026-11-25'
    a['reset'].update(payment_lag=3, initial_method='FX', index='NO_SUCH_FX_FIXING')
    for leg in a['legs']:
        leg.update(type='FIXED', payment_lag=0, final_exchange=False)
    result = variant('disabled_final_exchange', a)
    check('disabled lagged principal needs no historical FX fixing',
          near(result['npv_dirty'], 0, 1e-10) and not table(tmp/'disabled_final_exchange/cashflows.csv'))
    a['legs'][1]['final_exchange'] = True
    variant('enabled_final_exchange_missing_fixing', a, fail='Missing published historical fixing')
    a['reset'].update(initial_method='EXPLICIT', initial_fx=1.08)
    variant('enabled_final_exchange', a)
    pending = table(tmp/'enabled_final_exchange/cashflows.csv')
    check('outstanding lagged final principal survives settled coupons',
          len(pending) == 1 and pending[0]['type'] == 'FINAL'
          and near(pending[0]['signed_amount'], -10_800_000, 1e-7))

    a = read(root/'trades/rfr_shift.json')
    a['start'], a['end'] = '2021-01-04', '2024-01-04'
    result = variant('matured_inside_spread', a)
    check('matured inside-spread fair quote is undefined',
          result['fair_spread_leg0_bps'] == 'undefined')
    # Missing published history, duplicate pillars and unit errors are fail-closed.
    md=tmp/'market';shutil.copytree(market.parent,md);m=md/'market.json';(md/'fixings.csv').write_text('index,date,value,unit,published_utc\n');run('price',m,root/'trades/seasoned.json',tmp/'missing',fail='Missing published historical fixing')
    shutil.copy(market.parent/'fixings.csv',md/'fixings.csv');q=table(md/'quotes.csv');q.append(dict(q[0],id='DUPLICATE'))
    with (md/'quotes.csv').open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=q[0].keys());w.writeheader();w.writerows(q)
    run('build-curves',m,None,tmp/'duplicate',fail='Duplicate/non-increasing pillar')
    shutil.copy(market.parent/'quotes.csv',md/'quotes.csv');raw=(md/'quotes.csv').read_text();(md/'quotes.csv').write_text(raw.replace('DECIMAL','BAD_UNIT',1));run('validate-market',m,None,tmp/'bad_unit',fail='Rate quote unit invalid')
    shutil.copy(market.parent/'quotes.csv', md/'quotes.csv')
    write(m, dict(read(m), quote_metadata_file='quote_metadata.csv'))
    quote = table(md/'quotes.csv')[0]
    mid = float(quote['value'])
    metadata = md/'quote_metadata.csv'
    header = 'quote_id,observed_utc,source,bid,ask\n'
    metadata.write_text(header + f"{quote['id']},2026-11-26T00:00:00Z,DEMO,{mid-.001},{mid+.001}\n")
    run('build-curves', m, None, tmp/'provenance')
    row = table(tmp/'provenance/quote_metadata.csv')[0]
    check('calibration preserves observed quote provenance',
          row['quote_id'] == quote['id'] and row['unit'] == quote['unit'] and row['source'] == 'DEMO'
          and near(row['observed_mid'], mid, 1e-12) and near(row['calibration_input'], mid, 1e-12))
    metadata.write_text(header + f"{quote['id']},2026-11-27T00:00:00Z,DEMO,{mid-.001},{mid+.001}\n")
    run('validate-market', m, None, tmp/'future_quote', fail='Quote observation must be at or before market cutoff')
    metadata.write_text(header + f"{quote['id']},2026-11-26T00:00:00Z,DEMO,{mid+.001},{mid+.002}\n")
    run('validate-market', m, None, tmp/'invalid_bid_ask', fail='Quote mid outside bid/ask')
    # Coordinated scenario; historical FX reset values must remain fixed.
    scen=run('scenario',market,root/'trades/seasoned.json',tmp/'stress',extra=['--scenario',str(root/'data/usd/stress.json')]);stress=table(tmp/'stress/scenario.csv')[0];check('scenario P&L reconciliation',near(float(stress['shocked_npv'])-float(stress['base_npv']),stress['pnl'],1e-6))
    b=table(tmp/'stress/cashflows.csv');s=table(tmp/'stress/shocked/cashflows.csv');key=lambda x:(x['currency'],x['type'],x['accrual_start'],x['payment'])
    old={key(x):x for x in b if x['currency']=='USD' and x['notional_fixing'] and x['notional_fixing']<'2026-11-26'}
    check('historical reset invariant under scenario',bool(old) and all(near(x['notional'],old[key(x)]['notional'],1e-8) for x in s if key(x) in old))
    # independent small fixed leg direct DF negative rate case, no calibration assumptions.
    md2=tmp/'direct';shutil.copytree(market.parent,md2);j=read(md2/'market.json');j['curve_order']=['D.EUR.EUR','D.USD.USD','D.EUR.USD'];write(md2/'market.json',j)
    with (md2/'quotes.csv').open('w') as f:
        f.write('id,type,target,start,end,value,unit,template,leg\n');
        for id,r in [('D.EUR.EUR',-.01),('D.USD.USD',-.02),('D.EUR.USD',-.015)]:
            for e in ['2026-11-30','2032-12-31']:
                v=math.exp(-r*(date.fromisoformat(e)-date(2026,11,26)).days/365);f.write(f'{id}-{e},DF,{id},2026-11-26,{e},{v},DECIMAL,,0\n')
    z=run('price',md2/'market.json',trade,tmp/'negative');check('negative rates and discount factors above one',math.isfinite(float(z['npv_dirty'])) and all(float(x['discount_factor'])>1 for x in table(tmp/'negative/curves.csv')))
print(f'{len(passed)} checks passed.')
