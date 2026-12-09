#!/usr/bin/env python3
"""Synthetic exact-fit fixtures. Independent analytical flat-curve calculation.
No actual market quotes or official holiday data. Standard library only.
"""
import csv, json, math, calendar
from datetime import date, timedelta
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
TODAY=date(2026,11,26); SPOT=date(2026,11,30); S=1.10; PIP=.0001
R={'EUR':.022,'USD':.041}; CROSS={'USD':.025,'EUR':.038}; TERM=.030
D=lambda t,r: math.exp(-r*(t-TODAY).days/365)
def business(d): return d.weekday()<5
def advance(d,n):
    step=1 if n>=0 else -1
    while n:
        d+=timedelta(days=step)
        if business(d): n-=step
    return d
def mf(d):
    x=d
    while not business(x): x+=timedelta(days=1)
    if x.month!=d.month:
        x=d
        while not business(x): x-=timedelta(days=1)
    return x
def add_month(d,n):
    k=d.year*12+d.month-1+n; y,m=divmod(k,12); m+=1
    return date(y,m,min(d.day,calendar.monthrange(y,m)[1]))
def schedule(a,b,n):
    s=[a];i=1
    while add_month(a,i*n)<b:
        s.append(add_month(a,i*n));i+=1
    return [mf(x) for x in s+[b]]
def dump(path,obj): path.write_text(json.dumps(obj,indent=2)+'\n')
def write_csv(path,header,rows):
    with path.open('w',newline='') as f:
        w=csv.writer(f,lineterminator='\n');w.writerow(header);w.writerows(rows)
def leg(c,typ,side,months=3,notional=1e7,**kw):
    out=dict(currency=c,type=typ,direction=side,notional=notional,months=months,calendar='JOINT',fixing_calendar='JOINT',day_count='ACT/360',bdc='MF',stub='SHORT_BACK',payment_lag=0,initial_exchange=True,final_exchange=True,intermediate_exchange=True)
    if typ=='RFR': out.update(index='ESTR' if c=='EUR' else 'SOFR',projection=f'D.{c}.{c}')
    if typ=='TERM': out.update(index='EURIBOR3M',projection='P.EUR.EURIBOR3M',fixing_lag=2)
    if typ=='FIXED': out.update(fixed_rate=.03)
    out.update(kw);return out
def trade(id,legs,col='USD',reset='NONE',start=SPOT,end=date(2031,11,28),**kw):
    obj=dict(id=id,base='EUR',quote='USD',collateral=col,reporting=col,start=str(start),end=str(end),fair_leg=0,legs=legs,reset={'currency':reset})
    if reset!='NONE':obj['reset'].update(index='EURUSD',calendar='JOINT',months=3,fixing_lag=2,value_lag=2,payment_lag=0,initial_method='FX',bdc='MF')
    obj.update(kw);return obj
def disc(c,col,d):return D(d,R[c] if c==col else CROSS[col])
def fx(d,col):
    ratio=lambda x:disc('EUR',col,x)/disc('USD',col,x)
    return S*ratio(d)/ratio(SPOT)
def coupon_growth(c,a,b,term=False):return D(a,TERM if term else R[c])/D(b,TERM if term else R[c])-1
# Independent reference: aligned standard resets, analytically telescoped RFR.
def ccs_pv(t,spread0=None):
    col=t['collateral'];conv=fx(TODAY,col);a=date.fromisoformat(t['start']);b=date.fromisoformat(t['end']);reset=t['reset']['currency'];total=0
    for k,l in enumerate(t['legs']):
        c=l['currency'];d=1 if l['direction']=='RECEIVE' else -1;schedule_=schedule(a,b,l['months']);n=l['notional'];spread=l.get('spread',0) if k!=0 or spread0 is None else spread0
        def notion(x):
            if c!=reset:return n
            other=t['legs'][1-k]['notional'];rate=fx(x,col)
            if x==schedule_[0] and t['reset'].get('initial_method')=='EXPLICIT':rate=t['reset']['initial_fx']
            return other*(rate if c=='USD' else 1/rate)
        def pv(amount,dt):return d*amount*disc(c,col,dt)*(conv if c=='EUR' and col=='USD' else 1/conv if c=='USD' and col=='EUR' else 1)
        if l['initial_exchange']:total+=pv(-notion(schedule_[0]),schedule_[0])
        for i,(x,y) in enumerate(zip(schedule_,schedule_[1:])):
            N=notion(x)
            if i and c==reset:total+=pv(notion(schedule_[i-1])-N,x)
            alpha=(y-x).days/360;g=(l['fixed_rate']*alpha if l['type']=='FIXED' else coupon_growth(c,x,y,l['type']=='TERM'))
            total+=pv(N*(g+spread*alpha),advance(y,l['payment_lag']))
        if l['final_exchange']:total+=pv(notion(schedule_[-2]),schedule_[-1])
    return total
for col in ['USD','EUR']:
    path=ROOT/'data'/col.lower();path.mkdir(parents=True,exist_ok=True)
    quotes=[];order=[]
    for c in ['EUR','USD']:
        target=f'D.{c}.{c}';order.append(target)
        temp=trade(f'OIS_{c}',[leg(c,'FIXED','PAY',12,initial_exchange=False,final_exchange=False,intermediate_exchange=False),leg(c,'RFR','RECEIVE',12,initial_exchange=False,final_exchange=False,intermediate_exchange=False)],c,start=TODAY)
        name=f'ois_{c}.json';dump(path/name,temp)
        for mm in [1,3,6,12,24,36,60,84,120,180]:
            end=add_month(TODAY,mm);sc=schedule(TODAY,end,12);ann=sum((y-x).days/360*D(y,R[c]) for x,y in zip(sc,sc[1:]));rate=(1-D(sc[-1],R[c]))/ann
            quotes.append([f'{c}_OIS_{mm}M','OIS',target,TODAY,end,rate,'DECIMAL',name,0])
    target='P.EUR.EURIBOR3M';order.append(target)
    temp=trade('EUR_IRS',[leg('EUR','FIXED','PAY',12,initial_exchange=False,final_exchange=False,intermediate_exchange=False),leg('EUR','TERM','RECEIVE',3,initial_exchange=False,final_exchange=False,intermediate_exchange=False)],'EUR')
    dump(path/'irs_eur.json',temp)
    for mm in [3,6,12,24,36,60,84,120]:
        end=add_month(SPOT,mm);sc=schedule(SPOT,end,12);sf=schedule(SPOT,end,3);ann=sum((y-x).days/360*D(y,R['EUR']) for x,y in zip(sc,sc[1:]));flt=sum(coupon_growth('EUR',x,y,True)*D(y,R['EUR']) for x,y in zip(sf,sf[1:]));quotes.append([f'EUR_IRS_{mm}M','IRS',target,SPOT,end,flt/ann,'DECIMAL','irs_eur.json',0])
    foreign='EUR' if col=='USD' else 'USD';target=f'D.{foreign}.{col}';order.append(target)
    quotes.append(['FX_TODAY_SPOT','FX_ANCHOR',target,TODAY,SPOT,(S-fx(TODAY,col))/PIP,'PIPS','',0])
    for mm in [1,3,6,12]:
        end=mf(add_month(SPOT,mm));quotes.append([f'FX_{mm}M','FX_SWAP',target,SPOT,end,(fx(end,col)-S)/PIP,'PIPS','',0])
    temp=trade('MARKET_MTM',[leg('EUR','RFR','RECEIVE',payment_lag=2),leg('USD','RFR','PAY',notional=1.1e7,payment_lag=2)],col,'USD' if col=='USD' else 'EUR');dump(path/'ccs.json',temp)
    for mm in [24,36,60,84,120]:
        end=add_month(SPOT,mm);t=json.loads(json.dumps(temp));t['end']=str(end);p=ccs_pv(t,0);slope=(ccs_pv(t,.001)-p)/.001;quotes.append([f'CCS_{mm}M','CCS',target,SPOT,end,-p/slope*1e4,'BPS','ccs.json',0])
    write_csv(path/'quotes.csv',['id','type','target','start','end','value','unit','template','leg'],quotes)
    write_csv(path/'holidays.csv',['calendar','date'],[])
    rows=[];d=date(2026,5,1)
    while d<TODAY:
        if business(d):
            for idx,c in [('ESTR','EUR'),('SOFR','USD')]:
                nxt=advance(d,1);rate=(math.exp(R[c]*(nxt-d).days/365)-1)*360/(nxt-d).days
                # publication next business day, 09 UTC (synthetic)
                rows.append([idx,d,rate,'DECIMAL',f'{nxt}T09:00:00Z'])
            rows.append(['EURUSD',d,1.08,'OUTRIGHT',f'{d}T10:00:00Z'])
        d+=timedelta(days=1)
    write_csv(path/'fixings.csv',['index','date','value','unit','published_utc'],rows)
    dump(path/'market.json',dict(valuation_date=str(TODAY),cutoff_utc=f'{TODAY}T16:00:00Z',base='EUR',quote='USD',collateral=col,quality='SYNTHETIC',snapshot_id=f'DEMO-{col}-20261126',source='Independent flat-curve fixture',spot=S,spot_date=str(SPOT),pip_size=PIP,calendars={'JOINT':{'from':'2020-01-01','to':'2050-12-31','backend':'FILE'}},holidays_file='holidays.csv',quotes_file='quotes.csv',fixings_file='fixings.csv',curve_order=order))
    if col=='USD':
        t=trade('MTM_USD',[leg('EUR','RFR','RECEIVE',payment_lag=2,spread=-.0025),leg('USD','RFR','PAY',notional=1.1e7,payment_lag=2)],col,'USD',end=date(2031,11,30));dump(ROOT/'trades'/'mtm_usd.json',t)
        dump(ROOT/'reference'/'flat_reference.json',dict(npv=ccs_pv(t),fair_bps=-ccs_pv(t,0)/((ccs_pv(t,.001)-ccs_pv(t,0))/.001)*1e4,curve_rates=R,foreign_rate=CROSS[col]))
        for name,change in [('reverse_reset','EUR'),('constant','NONE')]:
            x=json.loads(json.dumps(t));x['id']=name;x['reset']['currency']=change;dump(ROOT/'trades'/f'{name}.json',x)
        x=json.loads(json.dumps(t));x['id']='seasoned';x['start']='2026-05-31';x['end']='2030-08-30';x['reset'].update(initial_method='EXPLICIT',initial_fx=1.08);dump(ROOT/'trades'/'seasoned.json',x)
        x=json.loads(json.dumps(t));x['id']='fixed_term';x['legs'][0]=leg('EUR','TERM','RECEIVE',3,spread=.001);x['legs'][1]=leg('USD','FIXED','PAY',6,notional=1.1e7,fixed_rate=.04);dump(ROOT/'trades'/'fixed_term.json',x)
        x=json.loads(json.dumps(t));x['id']='amortizing';x['legs'][0]['amortization']=[{'date':'2027-05-31','notional':8000000}];dump(ROOT/'trades'/'amortizing.json',x)
        x=json.loads(json.dumps(t));x['id']='rfr_shift';x['start']='2026-12-07';x['end']='2031-11-28';x['legs'][0].update(lookback=2,observation_shift=True,lockout=2,spread_inside=True);dump(ROOT/'trades'/'rfr_shift.json',x)
    else:
        t=trade('MTM_EUR',[leg('EUR','RFR','RECEIVE',payment_lag=2,spread=-.0025),leg('USD','RFR','PAY',notional=1.1e7,payment_lag=2)],col,'EUR',end=date(2031,11,30));dump(ROOT/'trades'/'mtm_eur.json',t)
print('Wrote synthetic fixtures; not market observations.')
