"""AMR-001: regresión y optimización reproducible, sin conexión al robot."""
from pathlib import Path
import argparse,json,hashlib,sys
import numpy as np
import pandas as pd
import sklearn
from sklearn.linear_model import LinearRegression
from sklearn.preprocessing import PolynomialFeatures, StandardScaler
from sklearn.pipeline import make_pipeline
from sklearn.ensemble import RandomForestRegressor
from sklearn.model_selection import KFold, GroupKFold
from sklearn.metrics import mean_absolute_error, r2_score
from sklearn.base import clone
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

SPEED={'LOW':.11121749,'MEDIUM':.14187874,'HIGH':.17253999}
ALPHA=[.8,1.,1.2]; XCOL=['vmax_m_s','alpha']; TARGET=['time_s','min_front_m']; LIMIT=.10
REQ=['order_id','vmax','firmware','configuration_id','scenario_id','campaign','quality','metrics_complete','fuzzy_active','collision','success','stop_mm','distance_source',*XCOL,*TARGET]
OUTFILES=['cv_metricas.csv','cv_predicciones.csv','cv_pliegues.csv','malla_400.csv','configuraciones_discretas.csv','seleccion.json','validacion_5.csv','validacion_resumen.json','malla.png','tasa_exito.csv','cobertura.csv']
def dump(p,d): p.write_text(json.dumps(d,indent=2,ensure_ascii=False,allow_nan=False),encoding='utf-8')
def models():
 return {'Lineal':make_pipeline(StandardScaler(),LinearRegression()),'Polinomial_2':make_pipeline(PolynomialFeatures(2,include_bias=False),StandardScaler(),LinearRegression()),'RandomForest':RandomForestRegressor(n_estimators=200,min_samples_leaf=2,random_state=42,n_jobs=1)}
def read(p):
 d=pd.read_csv(p,dtype={'order_id':str,'scenario_id':str,'configuration_id':str,'firmware':str}); missing=set(REQ)-set(d.columns)
 if missing: raise ValueError('Columnas ausentes: '+', '.join(sorted(missing)))
 if d.order_id.isna().any() or d.order_id.duplicated().any(): raise ValueError('IDs vacíos o duplicados: volver a Fase C.')
 for k in [*XCOL,*TARGET,'collision','success','metrics_complete','fuzzy_active','stop_mm']: d[k]=pd.to_numeric(d[k],errors='coerce')
 return d

def evaluate(data,out,configuration=None,firmware=None,scenario=None,reviewed=False,synthetic=False):
 out.mkdir(parents=True,exist_ok=True)
 for name in OUTFILES:
  (out/name).unlink(missing_ok=True)
 status={'modo':'PRUEBA_SINTETICA_NO_EXPERIMENTAL' if synthetic else 'EXPERIMENTAL','estado':'BLOQUEADO','filas_entrada':len(data),'restriccion_m':LIMIT,'version_sklearn':sklearn.__version__}
 def finish(reason):
  status['motivo']=reason;dump(out/'estado.json',status);return status
 eligible=data[(data.quality=='eligible') & (data.metrics_complete==1) & (data.fuzzy_active==1) & data.collision.isin([0,1]) & data.success.isin([0,1])].copy()
 if configuration is not None: eligible=eligible[eligible.configuration_id==configuration]
 if firmware is not None: eligible=eligible[eligible.firmware==firmware]
 if scenario is not None: eligible=eligible[eligible.scenario_id==scenario]
 f=eligible[eligible.campaign=='factorial'].copy()
 status['intentos_factoriales']=len(f)
 if f.empty:return finish('No existen órdenes factoriales elegibles. No se entrena ni se publica un óptimo.')
 for k in ['configuration_id','firmware','stop_mm','distance_source']:
  if f[k].isna().any() or f[k].nunique()!=1:return finish('Seleccionar/armonizar una configuración comparable: '+k)
 if f.scenario_id.isna().any():return finish('Faltan identificadores de escenario.')
 if not np.isfinite(f[XCOL+TARGET].to_numpy()).all() or (f.time_s<=0).any() or (f.min_front_m<0).any():return finish('Variables experimentales no válidas.')
 if not f.apply(lambda r:r.vmax in SPEED and abs(r.vmax_m_s-SPEED[r.vmax])<1e-5 and any(abs(r.alpha-a)<1e-7 for a in ALPHA),axis=1).all():return finish('Perfiles/consignas incompatibles con RC25: revisar calibración y diseño.')
 f['alpha']=f.alpha.round(1);f['clean_success']=(f.success==1)&(f.collision==0)
 coverage=f.groupby(['vmax','alpha']).agg(intentos=('order_id','size'),exitos_sin_colision=('clean_success','sum'),colisiones=('collision','sum')).reindex(pd.MultiIndex.from_product([list(SPEED),ALPHA],names=['vmax','alpha']),fill_value=0).reset_index()
 coverage['tasa_exito_sin_colision']=coverage.exitos_sin_colision/coverage.intentos.replace(0,np.nan);coverage.to_csv(out/'cobertura.csv',index=False);coverage.to_csv(out/'tasa_exito.csv',index=False)
 train=f[f.clean_success].reset_index(drop=True);status['candidatas_regresion']=len(train);status['celdas_con_3_intentos']=int((coverage.intentos>=3).sum());status['celdas_con_exito']=int((coverage.exitos_sin_colision>0).sum())
 if len(train)<10 or train[XCOL].drop_duplicates().shape[0]<6:return finish('Datos insuficientes para comparar los tres modelos (mínimo metodológico: 10 éxitos, 6 combinaciones).')
 groups=train.scenario_id;ng=groups.nunique()
 if ng>=2:
  splitter=GroupKFold(n_splits=min(5,ng));splits=list(splitter.split(train,groups=groups));scheme='GroupKFold por escenario'
 else:
  splits=list(KFold(5,shuffle=True,random_state=42).split(train));scheme='KFold5: un escenario, no demuestra generalización a otros'
 status.update(cv=scheme,folds=len(splits));X=train[XCOL];results=[];oof=[];folds=[];fit={};best={}
 for t in TARGET:
  y=train[t].to_numpy()
  for name,model in models().items():
   pred=np.full(len(train),np.nan)
   for i,(a,b) in enumerate(splits,1):
    if len(a)<6:return finish('Algún pliegue tiene menos de seis observaciones de entrenamiento.')
    m=clone(model).fit(X.iloc[a],y[a]);pred[b]=m.predict(X.iloc[b]);folds.append({'objetivo':t,'modelo':name,'fold':i,'n_train':len(a),'n_test':len(b),'MAE':mean_absolute_error(y[b],pred[b])})
   mae=float(mean_absolute_error(y,pred));r2=float(r2_score(y,pred)) if np.ptp(y)>0 else None
   results.append({'objetivo':t,'modelo':name,'MAE':mae,'R2_OOF':r2,'unidad':'s' if t=='time_s' else 'm'})
   oof.extend({'order_id':oid,'objetivo':t,'modelo':name,'real':float(v),'predicho':float(p)} for oid,v,p in zip(train.order_id,y,pred))
   fit[t,name]=clone(model).fit(X,y)
  best[t]=min((r for r in results if r['objetivo']==t),key=lambda r:r['MAE'])
 pd.DataFrame(results).to_csv(out/'cv_metricas.csv',index=False);pd.DataFrame(oof).to_csv(out/'cv_predicciones.csv',index=False);pd.DataFrame(folds).to_csv(out/'cv_pliegues.csv',index=False)
 status['modelos_seleccionados']={t:best[t]['modelo'] for t in TARGET}
 if (coverage.intentos<3).any() or (coverage.exitos_sin_colision==0).any():return finish('Regresión provisional; falta cobertura factorial (3 intentos y al menos un éxito por celda). No se publica óptimo.')
 if not reviewed:return finish('Modelos comparados; falta revisión humana de comparabilidad, independencia y efecto difuso. Usar --confirmar-comparabilidad solo tras verificar.')
 def predict(frame):
  z=frame.copy();z['tiempo_pred_s']=fit['time_s',best['time_s']['modelo']].predict(z[XCOL]);z['distancia_frontal_pred_m']=fit['min_front_m',best['min_front_m']['modelo']].predict(z[XCOL]);z['distancia_menos_MAE_m']=z.distancia_frontal_pred_m-best['min_front_m']['MAE'];z['factible_modelo']=(z.distancia_frontal_pred_m>=LIMIT)&(z.tiempo_pred_s>0);z['margen_heuristico_ok']=z.distancia_menos_MAE_m>=LIMIT;return z
 grid=predict(pd.DataFrame([(v,a) for v in np.linspace(min(SPEED.values()),max(SPEED.values()),20) for a in np.linspace(.8,1.2,20)],columns=XCOL));grid.to_csv(out/'malla_400.csv',index=False)
 discrete=predict(pd.DataFrame([(v,a,p) for p,v in SPEED.items() for a in ALPHA],columns=[*XCOL,'vmax'])).merge(coverage,on=['vmax','alpha']);discrete['permitido_RC25_auto_replan']=discrete.vmax.isin(['MEDIUM','HIGH']) & (discrete.alpha==1.2);discrete['sin_colisiones_observadas']=discrete.colisiones==0;discrete['exito_observado_ge_80']=discrete.tasa_exito_sin_colision>=.8;discrete.to_csv(out/'configuraciones_discretas.csv',index=False)
 def pick(z):
  if z.empty:return None
  r=z.sort_values(['tiempo_pred_s','distancia_frontal_pred_m'],ascending=[True,False]).iloc[0];return {k:(v.item() if hasattr(v,'item') else v) for k,v in r.to_dict().items()}
 opt=pick(grid[grid.factible_modelo]); disc=pick(discrete[discrete.factible_modelo & discrete.sin_colisiones_observadas & discrete.exito_observado_ge_80]); rc=pick(discrete[discrete.factible_modelo & discrete.permitido_RC25_auto_replan & discrete.sin_colisiones_observadas & discrete.exito_observado_ge_80]); robust=pick(discrete[discrete.factible_modelo & discrete.margen_heuristico_ok & discrete.permitido_RC25_auto_replan & discrete.sin_colisiones_observadas & discrete.exito_observado_ge_80]); selection={'modo':status['modo'],'optimo_virtual':opt,'candidato_discreto':disc,'candidato_RC25_auto_replan':rc,'candidato_RC25_margen_heuristico':robust,'modelo':best,'firmware':str(f.firmware.iloc[0]),'configuration_id':str(f.configuration_id.iloc[0]),'stop_mm':float(f.stop_mm.iloc[0]),'distance_source':str(f.distance_source.iloc[0]),'ids_factoriales':f.order_id.tolist(),'escenarios_factoriales':sorted(f.scenario_id.unique().tolist()),'advertencia':'Predicción frontal, no garantía de seguridad. El margen MAE no es intervalo de confianza. No envía comandos al robot.'};dump(out/'seleccion.json',selection)
 fig,ax=plt.subplots(figsize=(7.5,5));im=ax.contourf(np.sort(grid.vmax_m_s.unique()),np.sort(grid.alpha.unique()),grid.tiempo_pred_s.to_numpy().reshape(20,20).T,20);fig.colorbar(im,ax=ax,label='Tiempo predicho (s)');bad=grid[~grid.factible_modelo];ax.scatter(bad.vmax_m_s,bad.alpha,s=6,c='gray',label='No factible');
 if opt:ax.scatter(opt['vmax_m_s'],opt['alpha'],marker='*',s=120,c='red',label='Óptimo virtual')
 ax.set(xlabel='Consigna máxima (m/s)',ylabel='Escala α',title=('PRUEBA SINTÉTICA — ' if synthetic else '')+'Malla de optimización');ax.legend(loc='best');fig.tight_layout();fig.savefig(out/'malla.png',dpi=170);plt.close(fig)
 status['estado']='PREDICCIONES_DISPONIBLES_NO_VALIDADAS' if opt else 'SIN_SOLUCION_FACTIBLE';status['malla']=len(grid);return finish('Requiere cinco órdenes independientes con configuración seleccionada; no acredita seguridad física.')

def validate(data,selection,out):
 # Evaluate against frozen predictions, never refit on validation rows.
 if selection['modo']!='EXPERIMENTAL':raise ValueError('No se admite una selección sintética para validar el robot.')
 p=selection['candidato_RC25_auto_replan'];
 if p is None:raise ValueError('No hay candidato RC25 apto para validación.')
 v=data[(data.campaign=='validation') & (data.quality=='eligible') & (data.metrics_complete==1) & (data.fuzzy_active==1)].copy()
 v=v[(v.configuration_id==selection['configuration_id']) & (v.firmware==selection['firmware']) & (v.distance_source==selection['distance_source']) & np.isclose(v.stop_mm,selection['stop_mm']) & (v.vmax==p['vmax']) & np.isclose(v.vmax_m_s,p['vmax_m_s']) & np.isclose(v.alpha,p['alpha'])]
 if set(v.order_id)&set(selection['ids_factoriales']):raise ValueError('Fuga: IDs de entrenamiento en validación.')
 if not np.isfinite(v[TARGET].to_numpy()).all() or (v.time_s<=0).any() or (v.min_front_m<0).any() or not v.success.isin([0,1]).all() or not v.collision.isin([0,1]).all():raise ValueError('Mediciones inválidas en validación.')
 v['tiempo_pred_s']=p['tiempo_pred_s'];v['distancia_pred_m']=p['distancia_frontal_pred_m'];ok=(v.success==1)&(v.collision==0);v['error_abs_tiempo_s']=np.where(ok,abs(v.time_s-v.tiempo_pred_s),np.nan);v['error_abs_distancia_m']=np.where(ok,abs(v.min_front_m-v.distancia_pred_m),np.nan);v.to_csv(out/'validacion_5.csv',index=False)
 n=len(v);result={'n':n,'minimo_5_alcanzado':n>=5,'exitos_sin_colision':int(ok.sum()),'colisiones':int(v.collision.sum()),'tasa_exito_sin_colision':float(ok.mean()) if n else None,'MAE_tiempo_s':float(v.loc[ok,'error_abs_tiempo_s'].mean()) if ok.any() else None,'MAE_distancia_m':float(v.loc[ok,'error_abs_distancia_m'].mean()) if ok.any() else None,'distancia_frontal_min_observada_m':float(v.min_front_m.min()) if n else None,'nota':'Incluye todos los intentos elegibles; errores de regresión solo en éxitos sin colisión. Verificar independencia física.'};dump(out/'validacion_resumen.json',result);return result

def main():
 p=argparse.ArgumentParser();p.add_argument('--entrada',type=Path,default=Path('datos/ordenes_elegibles.csv'));p.add_argument('--salida',type=Path,default=Path('resultados'));p.add_argument('--configuration');p.add_argument('--firmware');p.add_argument('--scenario');p.add_argument('--confirmar-comparabilidad',action='store_true');p.add_argument('--validar',type=Path,help='seleccion.json congelado antes de nuevos ensayos');a=p.parse_args();d=read(a.entrada);a.salida.mkdir(parents=True,exist_ok=True)
 if a.validar: result=validate(d,json.loads(a.validar.read_text(encoding='utf-8')),a.salida)
 else:result=evaluate(d,a.salida,a.configuration,a.firmware,a.scenario,a.confirmar_comparabilidad);result['sha256_entrada']=hashlib.sha256(a.entrada.read_bytes()).hexdigest();dump(a.salida/'estado.json',result)
 print(json.dumps(result,indent=2,ensure_ascii=False))
if __name__=='__main__':main()
