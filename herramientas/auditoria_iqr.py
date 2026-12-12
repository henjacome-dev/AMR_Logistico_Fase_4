from pathlib import Path
import numpy as np,pandas as pd, sklearn, json, time, platform
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
from sklearn.neighbors import KNeighborsClassifier
from sklearn.tree import DecisionTreeClassifier
from sklearn.svm import SVC
from sklearn.neural_network import MLPClassifier
from sklearn.cluster import KMeans
from sklearn.decomposition import PCA
from sklearn.metrics import accuracy_score,f1_score,adjusted_rand_score,silhouette_score,confusion_matrix
from sklearn.feature_selection import mutual_info_classif
from sklearn.base import clone
from threadpoolctl import threadpool_limits
import itertools,sys

def run(root, dest):
    root,dest=Path(root),Path(dest); data=dest/'datos/IQR'; out=dest/'resultados/IQR'; data.mkdir(parents=True,exist_ok=True); out.mkdir(parents=True,exist_ok=True)
    keys=['captura_id','muestra']; ch=['R','G','B','C']; groups=['estacion','altura_mm','iluminacion']; feat=['r','b','G_C']; labels=['E1','E2','E3','E4']; flag='IQR_estacion_altura_iluminacion'
    x=pd.read_csv(root/'datos/color_procesado.csv'); raw=pd.read_csv(root/'datos/color_crudo.csv'); audit=pd.read_csv(root/'resultados/IQR1600_auditoria.csv'); folds=pd.read_csv(root/'datos/IJ_folds.csv')
    assert len(x)==1600 and not x.duplicated(keys).any() and len(raw)==1600 and not raw.duplicated(keys).any()
    def mask(g):
        a=g.groupby(groups)[ch]; q1=a.transform('quantile',q=.25); q3=a.transform('quantile',q=.75); i=q3-q1
        return g[ch].lt(q1-1.5*i)|g[ch].gt(q3+1.5*i)
    m=mask(x); x[flag]=m.any(axis=1); check=x[keys+[flag]].merge(audit[keys+[flag]],on=keys,validate='1:1'); assert (check[flag+'_x']==check[flag+'_y']).all() and x[flag].sum()==137
    z=x.loc[x[flag]].copy(); z['canales_IQR']=m.loc[z.index].apply(lambda r:','.join(r.index[r]),axis=1); z.to_csv(data/'lecturas_137.csv',index=False)
    x.loc[~x[flag]].drop(columns=flag).to_csv(data/'color_procesado_sin_IQR.csv',index=False)
    raw.merge(x[keys+[flag]],on=keys,validate='1:1').query(f'not {flag}').drop(columns=flag).to_csv(data/'color_crudo_sin_IQR.csv',index=False)
    counts=x.groupby(groups+['particion'])[flag].agg(n='size',marcadas='sum').reset_index(); counts['conservadas']=counts.n-counts.marcadas; counts.to_csv(out/'distribucion.csv',index=False)
    x.groupby(groups)[flag].agg(n='size',marcadas='sum').to_csv(out/'por_grupo.csv'); x.groupby('particion')[flag].agg(n='size',marcadas='sum').to_csv(out/'por_particion.csv')
    def mlp():return MLPClassifier(hidden_layer_sizes=(8,),activation='tanh',solver='lbfgs',alpha=.001,max_iter=2000,random_state=42)
    models={'kNN':(feat, KNeighborsClassifier(n_neighbors=5)), 'Arbol':(feat,DecisionTreeClassifier(max_depth=4,random_state=42)), 'SVM':(feat,SVC(C=1,kernel='rbf',gamma='scale')), 'MLP':(feat,mlp()), 'Umbral_HSV':(None,None),'MLP_RGB':(['R','G','B'],mlp())}
    def fit(name,t):
        fs,model=models[name];return None if model is None else make_pipeline(StandardScaler(),clone(model)).fit(t[fs].to_numpy(),t.estacion)
    def pred(name,model,t):
        fs,_=models[name]; h=t.H.to_numpy(); return np.select([(h<30)|(h>=300),h<90,h<180],['E4','E2','E3'],default='E1') if model is None else model.predict(t[fs].to_numpy())
    def metrics(t,p):return dict(n=len(t),aciertos=int((t.estacion==p).sum()),exactitud=accuracy_score(t.estacion,p),f1_macro=f1_score(t.estacion,p,labels=labels,average='macro',zero_division=0))
    tr=x.query("particion=='entrenamiento'").merge(folds[keys+['fold']],on=keys,validate='1:1'); assert len(tr)==560
    rows=[]; cv=[]; km=[]; ari=[]; predictions=[]; timings=[]; features=[]; foldcounts=[]; calibration=[]; clusters=[]
    import colorsys
    red=pd.read_csv(root/'datos/D03_calibracion/SRE_TCS_rojoprote.csv').rename(columns=dict(a='R',b='G',c='B',d='C')); red['estacion']='E4'; total=red.R+red.G+red.B; red['r']=red.R/total; red['b']=red.B/total; red['G_C']=red.G/red.C; red['H']=[360*colorsys.rgb_to_hsv(*r)[0] for r in red[['R','G','B']].to_numpy(float)]
    with threadpool_limits(limits=1):
      for variant in ['con_IQR','sin_137','IQR_solo_entrenamiento']:
        # sin_137: exact original descriptive flags; third arm recomputes bounds only on training.
        t=tr if variant=='con_IQR' else tr.loc[~tr[flag]] if variant=='sin_137' else tr.loc[~mask(tr).any(axis=1)]
        for k in range(1,6):
          a,b=tr[tr.fold!=k],tr[tr.fold==k]; a=a if variant=='con_IQR' else a.loc[~a[flag]] if variant=='sin_137' else a.loc[~mask(a).any(axis=1)]
          foldcounts.append(dict(variante=variant,fold=k,n_train=len(a),n_test=len(b)))
          for name in models:
            model=fit(name,a); cv.append(dict(variante=variant,modelo=name,fold=k,**metrics(b,pred(name,model,b))))
        for name in models:
          model=fit(name,t)
          calibration.append(dict(variante=variant,modelo=name,n=len(red),aciertos=int((pred(name,model,red)=='E4').sum()),exactitud=float((pred(name,model,red)=='E4').mean())))
          for part,g in x.groupby('particion',sort=False):
            for evaluation,sub in [('comun',g),('sin_marcadas',g.loc[~g[flag]])]:
              p=pred(name,model,sub); rows.append(dict(variante=variant,modelo=name,particion=part,evaluacion=evaluation,n_train=len(t),**metrics(sub,p)))
              if evaluation=='comun':
                predictions.append(sub[keys+['estacion','particion',flag]].assign(variante=variant,modelo=name,predicha=p))
          if variant in ['con_IQR','sin_137']:
            # Identical timing methodology for both arms, including feature extraction from RGBC.
            rt=x.query("particion=='prueba'")[ch].to_numpy(float); rng=np.random.default_rng(42); times=[]
            def infer(row):
              R,G,B,C=row.T
              if name=='Umbral_HSV':
                import colorsys
                h=np.array([360*colorsys.rgb_to_hsv(*r) [0] for r in row[:,:3]]); return np.select([(h<30)|(h>=300),h<90,h<180],['E4','E2','E3'],default='E1')
              return model.predict(row[:,:3] if name=='MLP_RGB' else np.column_stack([R/(R+G+B),B/(R+G+B),G/C]))
            for i in range(100):infer(rt[i:i+1])
            for j in rng.integers(len(rt),size=1000):
              row=rt[j:j+1]; start=time.perf_counter_ns(); infer(row); times.append((time.perf_counter_ns()-start)/1000)
            timings.append(dict(variante=variant,modelo=name,n=1000,mediana_us=np.median(times),media_us=np.mean(times),p95_us=np.percentile(times,95)))
        scaler=StandardScaler().fit(t[feat]); Xt=scaler.transform(t[feat]); pca=PCA(n_components=2).fit(Xt); candidates={}
        for k in range(2,7):
          model=KMeans(n_clusters=k,random_state=42,n_init=50,max_iter=300).fit(Xt); candidates[k]=model; km.append(dict(variante=variant,k=k,n_train=len(t),inercia=model.inertia_,silueta=silhouette_score(Xt,model.labels_),ARI_train=adjusted_rand_score(t.estacion,model.labels_)))
        scores=[r for r in km if r['variante']==variant]; best=max(scores,key=lambda r:r['silueta'])['k']; kk=candidates[best]
        for part,g in x.groupby('particion'):
          xx=scaler.transform(g[feat]); pp=pca.transform(xx); clusters.append(g[keys+['estacion','particion',flag]].assign(variante=variant,cluster=kk.predict(xx),PC1=pp[:,0],PC2=pp[:,1]))
          for evaluation,sub in [('comun',g),('sin_marcadas',g.loc[~g[flag]])]:
            ar=adjusted_rand_score(sub.estacion,kk.predict(scaler.transform(sub[feat]))); ari.append(dict(variante=variant,k=best,particion=part,evaluacion=evaluation,n=len(sub),ARI=ar,PCA_varianza=pca.explained_variance_ratio_.sum()))
        # Repeat feature ranking on training alone; retain original features in comparison to isolate IQR effect.
        F=['R','G','B','C','r','g','b','H','S','R_C','G_C','B_C']; eligible=['r','g','b','S','R_C','G_C','B_C']; X=t[F]; corr=X.corr(); mi=pd.Series(mutual_info_classif(StandardScaler().fit_transform(X),t.estacion,n_neighbors=3,random_state=42),index=F); med=t.groupby(['estacion','iluminacion'])[eligible].median(); c=(med.groupby(level=0).std(ddof=0)/med.groupby(level=0).mean()).mean(); ranks=[]
        for fs in itertools.combinations(eligible,3):
          if set(fs)=={'r','g','b'}:continue
          mc=max(abs(corr.loc[a,b]) for a,b in itertools.combinations(fs,2))
          if mc<.95:ranks.append(dict(terna=','.join(fs),MI_media=mi[list(fs)].mean(),CV_medio=c[list(fs)].mean(),max_abs_pearson=mc))
        r=pd.DataFrame(ranks); r['empate']=r.MI_media>=r.MI_media.max()-.01; r=r.sort_values(['empate','CV_medio','max_abs_pearson','terna'],ascending=[False,True,True,True]); r.assign(variante=variant).to_csv(out/f'ranking_{variant}.csv',index=False); features.append(dict(variante=variant,n_train=len(t),terna_elegida=r.iloc[0].terna))
    res=pd.DataFrame(rows); res.to_csv(out/'metricas.csv',index=False); cv=pd.DataFrame(cv); cv.to_csv(out/'cv5_folds.csv',index=False); cv.groupby(['variante','modelo']).agg(exactitud_cv=('exactitud','mean'),exactitud_sd=('exactitud','std'),f1_cv=('f1_macro','mean'),f1_sd=('f1_macro','std')).reset_index().to_csv(out/'cv5_resumen.csv',index=False); pd.DataFrame(foldcounts).to_csv(out/'cv5_tamanos.csv',index=False); pd.DataFrame(km).to_csv(out/'kmeans.csv',index=False); pd.DataFrame(ari).to_csv(out/'ARI_PCA.csv',index=False); pd.concat(predictions).to_csv(out/'predicciones.csv',index=False); pd.DataFrame(timings).to_csv(out/'inferencia.csv',index=False); pd.DataFrame(features).to_csv(out/'seleccion_caracteristicas.csv',index=False)
    pd.DataFrame(calibration).to_csv(out/'D03_rojo_protegido.csv',index=False); pd.concat(clusters).to_csv(out/'clusters_PCA.csv',index=False)
    (out/'entorno.json').write_text(json.dumps(dict(python=platform.python_version(),sklearn=sklearn.__version__,numpy=np.__version__,pandas=pd.__version__,seed=42),indent=2))
    print(res.query("evaluacion=='comun' and particion!='entrenamiento'").pivot(index=['variante','modelo'],columns='particion',values='exactitud').to_string()); print(pd.DataFrame(km).query('k==4').to_string(index=False)); print(pd.DataFrame(ari).query("evaluacion=='comun' and particion=='iluminacion_alta'").to_string(index=False));print(pd.DataFrame(features)); print(pd.DataFrame(timings).to_string(index=False))
if __name__=='__main__':
    run(Path(sys.argv[1]) if len(sys.argv)>1 else Path.cwd(),Path(sys.argv[2]) if len(sys.argv)>2 else Path.cwd())
