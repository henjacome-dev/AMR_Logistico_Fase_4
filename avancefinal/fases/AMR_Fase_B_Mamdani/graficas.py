from referencia import *
import matplotlib.pyplot as plt
for name,sets,x,labels,xlab in [('entrada',IN,np.linspace(0,100,501),['Cerca','Media','Lejos'],'Distancia normalizada (cm)'),('salida',OUT,np.linspace(OUT.min(),OUT.max(),501),['LOW','MEDIUM','HIGH'],'Velocidad (cm/s)')]:
 fig,ax=plt.subplots(figsize=(7,3.5));
 for p,l in zip(sets,labels):ax.plot(x,mf(x,p),label=l)
 ax.set(xlabel=xlab,ylabel='Pertenencia',ylim=(-.03,1.05));ax.legend();ax.grid(alpha=.2);fig.tight_layout();fig.savefig(P/f'membresia_{name}.png',dpi=180);plt.close(fig)
fig,ax=plt.subplots(figsize=(7,3.5));
for a in [8,10,12]:
 x=np.linspace(0,120,241);ax.plot(x,[evaluate(v*10,a)[-1] for v in x],label=f'α={a/10:.1f}')
ax.set(xlabel='Distancia física (cm)',ylabel='Centroide (cm/s)');ax.legend();ax.grid(alpha=.2);fig.tight_layout();fig.savefig(P/'respuesta_difusa.png',dpi=180)
