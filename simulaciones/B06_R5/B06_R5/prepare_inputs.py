from pathlib import Path
import pandas as pd,numpy as np,base
O=Path(__file__).parent
INPUT=['ganancia_avance','ganancia_reversa','ganancia_giro','deriva_deg_cm','desequilibrio_pivote','error_distancia_cm','error_lateral_cm','error_angulo_deg','caja_x_cm','caja_y_cm','IR_offset_cm','IR_semiancho_cm']+[f'ganancia_s_{i}' for i in range(1,9)]+[f'ganancia_theta_{i}' for i in range(1,9)]
for seed in [4512026,7812026,5512027]:
 if seed!=5512027:df=pd.read_csv(O.parent/'B06_MC_realimentado'/f'baseline_{seed}.csv.gz')
 else:
  rng=np.random.default_rng(seed);base.run('nominal',base.P['nominal'],1,rng);df=pd.concat([pd.DataFrame(base.run(name,base.P[name],5000,rng)[0]) for name in ['bajo','medio','alto','sesgo']],ignore_index=True)
 df.groupby('escenario',sort=False).head(100)[['escenario','id']+INPUT].to_csv(O/f'inputs_{seed}.csv',index=False,float_format='%.17g')
