"""Linea base fija r,b,G/C; reproduce CV5 existente sin usar datos externos para calibrar.
Uso: python herramientas/validacion_umbrales.py [raiz_datos] [raiz_resultados]
"""
from pathlib import Path
import sys, json, hashlib, time, colorsys, platform
import numpy as np
import pandas as pd
import sklearn
from sklearn.metrics import accuracy_score, f1_score, confusion_matrix
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
from sklearn.neighbors import KNeighborsClassifier
from sklearn.tree import DecisionTreeClassifier
from sklearn.svm import SVC
from sklearn.neural_network import MLPClassifier
from threadpoolctl import threadpool_limits

LABELS=['E1','E2','E3','E4']; KEYS=['captura_id','muestra']; FEATURES=['r','b','G_C']
# Predefined interpretable topology: red by red chromaticity, green by G/C, blue by blue chromaticity; remaining yellow.
RULES=[('r','E4'),('G_C','E3'),('b','E1')]
MODELS=['kNN','Arbol','SVM','MLP','Umbral_r_b_G_C','Umbral_HSV']
def features(raw):
    R,G,B,C=np.asarray(raw,dtype=float).T; total=R+G+B
    if not (np.isfinite(raw).all() and (total>0).all() and (C>0).all()): raise ValueError('RGBC invalido')
    return np.column_stack((R/total,B/total,G/C))
def calibrate(train):
    thresholds={}; rows=[]
    for feature,label in RULES:
        lo=float(train.loc[train.estacion==label,feature].min()); hi=float(train.loc[train.estacion!=label,feature].max())
        if lo<=hi: raise ValueError(f'Clases no separables para regla fija: {feature}, {label}')
        thresholds[feature]=(lo+hi)/2
        rows.append(dict(caracteristica=feature,estacion_objetivo=label,max_otras=hi,min_objetivo=lo,umbral=thresholds[feature],margen=lo-hi))
    return thresholds,rows

def predict_fixed(X,t):
    r,b,gc=X.T
    return np.select([r>t['r'],gc>t['G_C'],b>t['b']],['E4','E3','E1'],default='E2')
def fit(name,t):
    if name=='Umbral_r_b_G_C': return calibrate(t)[0]
    if name=='Umbral_HSV': return None
    m={'kNN':KNeighborsClassifier(n_neighbors=5),'Arbol':DecisionTreeClassifier(max_depth=4,random_state=42),'SVM':SVC(C=1,kernel='rbf',gamma='scale'),'MLP':MLPClassifier(hidden_layer_sizes=(8,),activation='tanh',solver='lbfgs',alpha=.001,max_iter=2000,random_state=42)}[name]
    return make_pipeline(StandardScaler(),m).fit(t[FEATURES].to_numpy(),t.estacion)
def predict_raw(name,model,raw):
    if name=='Umbral_HSV':
        h=np.array([360*colorsys.rgb_to_hsv(*row)[0] for row in raw[:,:3]])
        return np.select([(h<30)|(h>=300),h<90,h<180],['E4','E2','E3'],default='E1')
    X=features(raw)
    return predict_fixed(X,model) if name=='Umbral_r_b_G_C' else model.predict(X)
def raw(t): return t[['R','G','B','C']].to_numpy(float)
def score(t,p): return dict(n=len(t),aciertos=int((t.estacion==p).sum()),exactitud=accuracy_score(t.estacion,p),f1_macro=f1_score(t.estacion,p,average='macro',labels=LABELS,zero_division=0))
def run(root,dest):
    root,dest=Path(root),Path(dest); out=dest/'resultados/umbrales';out.mkdir(parents=True,exist_ok=True)
    src=root/'datos/color_procesado.csv'; foldpath=root/'datos/IJ_folds.csv'
    x=pd.read_csv(src); folds=pd.read_csv(foldpath)
    assert len(x)==1600 and not x.duplicated(KEYS).any()
    assert np.allclose(features(raw(x)),x[FEATURES].to_numpy(),rtol=1e-10,atol=1e-12)
    t=x.query("particion=='entrenamiento'").merge(folds[KEYS+['fold']],on=KEYS,validate='1:1'); assert len(t)==560 and len(folds)==560 and set(t.fold)==set(range(1,6))
    assert x.groupby('particion').size().to_dict()=={'entrenamiento':560,'validacion':120,'prueba':120,'iluminacion_alta':400,'prueba_altura_50mm':400}
    cv=[]; bounds=[]; metrics=[]; preds=[]; cms=[]; times=[]; samples=[]
    with threadpool_limits(limits=1):
        for k in range(1,6):
            a,b=t[t.fold!=k],t[t.fold==k]; assert len(a)==448 and len(b)==112
            _,rows=calibrate(a);bounds.extend(dict(ajuste=f'fold_{k}',n_train=len(a),**r) for r in rows)
            for name in MODELS:
                model=fit(name,a); p=predict_raw(name,model,raw(b));cv.append(dict(modelo=name,fold=k,n_train=len(a),**score(b,p)))
        thresholds,rows=calibrate(t);bounds.extend(dict(ajuste='final',n_train=len(t),**r) for r in rows)
        rt=raw(x.query("particion=='prueba'")); rng=np.random.default_rng(42); indices=rng.integers(len(rt),size=1000)
        for name in MODELS:
            model=fit(name,t)
            for part,g in x.groupby('particion'):
                p=predict_raw(name,model,raw(g));metrics.append(dict(modelo=name,particion=part,**score(g,p)))
                preds.append(g[KEYS+['estacion','particion']].assign(modelo=name,predicha=p))
                cm=confusion_matrix(g.estacion,p,labels=LABELS)
                cms.extend(dict(modelo=name,particion=part,real=l,predicha=j,n=int(cm[i,k])) for i,l in enumerate(LABELS) for k,j in enumerate(LABELS))
            for j in range(100):predict_raw(name,model,rt[j:j+1])
            elapsed=[]
            for j in indices:
                row=rt[j:j+1];start=time.perf_counter_ns();predict_raw(name,model,row);elapsed.append((time.perf_counter_ns()-start)/1000)
            times.append(dict(modelo=name,n=1000,mediana_us=float(np.median(elapsed)),media_us=float(np.mean(elapsed)),p95_us=float(np.percentile(elapsed,95))))
            samples.extend(dict(modelo=name,i=i,tiempo_us=v) for i,v in enumerate(elapsed))
    cv=pd.DataFrame(cv); metric=pd.DataFrame(metrics); time_df=pd.DataFrame(times)
    summary=cv.groupby('modelo',sort=False).agg(exactitud_CV=('exactitud','mean'),sd_exactitud_CV=('exactitud','std'),F1_CV=('f1_macro','mean'),sd_F1_CV=('f1_macro','std')).reset_index()
    table=summary.merge(time_df,on='modelo');
    for part,suffix in [('prueba','prueba'),('iluminacion_alta','alta'),('prueba_altura_50mm','50mm')]:
        table=table.merge(metric.query('particion==@part')[['modelo','exactitud','f1_macro']].rename(columns={'exactitud':'exactitud_'+suffix,'f1_macro':'F1_'+suffix}),on='modelo')
    table['caracteristicas']=table.modelo.map(lambda n:'H (HSV)' if n=='Umbral_HSV' else 'r,b,G/C')
    for name,df in [('umbrales_por_fold',pd.DataFrame(bounds)),('cv5_folds',cv),('cv5_resumen',summary),('metricas_particiones',metric),('predicciones',pd.concat(preds)),('matrices_confusion',pd.DataFrame(cms)),('inferencia_PC',time_df),('inferencia_muestras_us',pd.DataFrame(samples)),('Tabla4_actualizada',table)]: df.to_csv(out/f'{name}.csv',index=False)
    (out/'umbrales_finales.json').write_text(json.dumps(thresholds,indent=2)+'\n')
    (out/'entorno.json').write_text(json.dumps(dict(python=platform.python_version(),numpy=np.__version__,pandas=pd.__version__,sklearn=sklearn.__version__,platform=platform.platform(),threads=1,warmups=100,repeticiones=1000,seed=42,fuentes={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in [src,foldpath]}),indent=2)+'\n')
    print(pd.DataFrame(bounds).query("ajuste=='final'").to_string(index=False));print(table.to_string(index=False));print(metric.query("modelo=='Umbral_r_b_G_C'").to_string(index=False));return table
if __name__=='__main__':run(Path(sys.argv[1]) if len(sys.argv)>1 else Path.cwd(),Path(sys.argv[2]) if len(sys.argv)>2 else Path.cwd())
