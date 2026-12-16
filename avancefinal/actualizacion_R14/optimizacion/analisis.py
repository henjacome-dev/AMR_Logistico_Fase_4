from pathlib import Path
import numpy as np,pandas as pd
from sklearn.model_selection import LeaveOneGroupOut,cross_val_predict
from sklearn.linear_model import LinearRegression
from sklearn.preprocessing import PolynomialFeatures,StandardScaler
from sklearn.pipeline import make_pipeline
from sklearn.ensemble import RandomForestRegressor
from sklearn.dummy import DummyRegressor
from sklearn.metrics import mean_absolute_error,mean_squared_error,r2_score
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
P=Path(__file__).resolve().parent
d=pd.read_csv(P/'datos_reales.csv'); assert len(d)==29 and d.id.is_unique and d.data_origin.eq('REAL').all(); assert d.alpha_confirmed.all()
features=['vmax_m_s','alpha']; keys=['speed','alpha']; route=d[d.origin.eq('D4') & d.destination.eq('A4')].copy(); s=route[route.success & route.delivery_time_s.notna()].copy(); obs=route[route.obstacle_stops.gt(0)].copy()
models={'Lineal':make_pipeline(StandardScaler(),LinearRegression()),'Polinomial_2':make_pipeline(StandardScaler(),PolynomialFeatures(2,include_bias=False),LinearRegression()),'Random_Forest':RandomForestRegressor(n_estimators=200,min_samples_leaf=2,random_state=42,n_jobs=1),'Referencia_media':DummyRegressor(strategy='mean')}
sets={'Tiempo_entrega':(s,'delivery_time_s'),'Distancia_entregas':(s,'min_front_m'),'Distancia_intentos_obstaculo':(obs,'min_front_m'),'Distancia_todos_29':(d,'min_front_m')}
metrics=[]; predictions=[]; winners={}; fitted={}
for name,(a,ycol) in sets.items():
    X=a[features]; y=a[ycol]; groups=a.speed+'_'+a.alpha.astype(str)
    for model,est in models.items():
        pred=cross_val_predict(est,X,y,groups=groups,cv=LeaveOneGroupOut())
        metrics.append(dict(objetivo=name,modelo=model,n=len(a),grupos=groups.nunique(),MAE=mean_absolute_error(y,pred),RMSE=mean_squared_error(y,pred)**.5,R2=r2_score(y,pred)))
        predictions.extend(dict(objetivo=name,modelo=model,id=i,real=t,predicho=p) for i,t,p in zip(a.id,y,pred))
    m=min([x for x in metrics if x['objetivo']==name and x['modelo']!='Referencia_media'],key=lambda x:x['MAE']); winners[name]=m['modelo']; from sklearn.base import clone
    fitted[name]=clone(models[m['modelo']]).fit(X,y)
M=pd.DataFrame(metrics); M.to_csv(P/'metricas_cv.csv',index=False);pd.DataFrame(predictions).to_csv(P/'predicciones_cv.csv',index=False)
# Both targets on the same completed missions; separate attempt-distance sensitivity.
G=pd.DataFrame([(v,a) for v in np.linspace(.123,.193,20) for a in np.linspace(.8,1.2,20)],columns=features)
D=pd.DataFrame([(v,a) for v in [.123,.150,.193] for a in [.8,1.,1.2]],columns=features)
for table in [G,D]:
    table['tiempo_pred_s']=fitted['Tiempo_entrega'].predict(table[features]);table['distancia_entregas_pred_m']=fitted['Distancia_entregas'].predict(table[features]);table['distancia_intentos_pred_m']=fitted['Distancia_intentos_obstaculo'].predict(table[features]);table['factible_pred_entregas']=table.distancia_entregas_pred_m.ge(.1);table['factible_pred_intentos']=table.distancia_intentos_pred_m.ge(.1);table['factible_ambas_pred']=table.factible_pred_entregas & table.factible_pred_intentos
G.to_csv(P/'malla_400.csv',index=False);D.to_csv(P/'combinaciones_9.csv',index=False)
agg=d.groupby(keys).agg(n=('id','size'),exitos=('success','sum'),tiempo_exitos_s=('delivery_time_s','mean'),dist_min_m=('min_front_m','min'),dist_media_m=('min_front_m','mean')).reset_index();agg['tasa_exito']=agg.exitos/agg.n;agg.to_csv(P/'resumen_factorial.csv',index=False)
print(M.to_string(index=False));print('GANADORES',winners);print('GRID');print(G.describe().to_string());print('FACTIBLE',G[['factible_pred_entregas','factible_pred_intentos','factible_ambas_pred']].sum());print('DISCRETAS',D.to_string(index=False));print('MAX DIST',G.loc[G.distancia_entregas_pred_m.idxmax()].to_dict());print('MIN T',G.loc[G.tiempo_pred_s.idxmin()].to_dict());print('OBS',len(obs),'exitos',len(s));print('4/??',s[s.min_front_m>=.1][['speed','alpha','delivery_time_s','min_front_m']].to_string(index=False));print('AGG',agg.to_string(index=False))
for name,(a,ycol) in sets.items():
    fig,ax=plt.subplots(figsize=(7,5)); z=pd.DataFrame(predictions);z=z[(z.objetivo==name)&(z.modelo==winners[name])];ax.scatter(z.real,z.predicho);lo=min(z.real.min(),z.predicho.min());hi=max(z.real.max(),z.predicho.max());ax.plot([lo,hi],[lo,hi],linestyle='--');ax.set(xlabel='Observado',ylabel='Predicción fuera de combinación',title=f'{name.replace("_"," ")} — {winners[name]}');fig.tight_layout();fig.savefig(P/f'cv_{name}.png',dpi=160);plt.close(fig)
for c,t in [('tiempo_pred_s','Tiempo predicho (s)'),('distancia_entregas_pred_m','Distancia frontal predicha (m)')]:
    fig,ax=plt.subplots(figsize=(7,5));p=G.pivot(index='alpha',columns='vmax_m_s',values=c);im=ax.imshow(p.values,origin='lower',aspect='auto',extent=[.123,.193,.8,1.2]);ax.set(xlabel='Velocidad nominal (m/s)',ylabel='α',title=t+' — exploratorio');fig.colorbar(im,ax=ax);fig.tight_layout();fig.savefig(P/f'{c}.png',dpi=160);plt.close(fig)
