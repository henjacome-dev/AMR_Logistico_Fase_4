import sys,tempfile,unittest,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from optimizar import *

def fixture():
 rows=[]
 for profile,v in SPEED.items():
  for a in ALPHA:
   for i in range(3):
    rows.append(dict(order_id=f'TEST_{profile}_{a}_{i}',vmax=profile,vmax_m_s=v,alpha=a,firmware='TEST',configuration_id='TEST',scenario_id='TEST',campaign='factorial',quality='eligible',metrics_complete=1,fuzzy_active=1,collision=0,success=1,stop_mm=120,distance_source='TEST',time_s=100-200*v+10*a+i*.2,min_front_m=.15-.1*v+.02*a+i*.001))
 return pd.DataFrame(rows)
class Tests(unittest.TestCase):
 def test_empty(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);s=evaluate(fixture().iloc[:0],p,synthetic=True);self.assertEqual(s['estado'],'BLOQUEADO');self.assertFalse((p/'seleccion.json').exists())
 def test_pipeline(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);s=evaluate(fixture(),p,reviewed=True,synthetic=True);self.assertEqual(s['malla'],400);self.assertEqual(len(pd.read_csv(p/'cv_metricas.csv')),6);self.assertEqual(len(pd.read_csv(p/'malla_400.csv')),400);self.assertEqual(len(pd.read_csv(p/'configuraciones_discretas.csv')),9);sel=json.loads((p/'seleccion.json').read_text());self.assertEqual(sel['modo'],'PRUEBA_SINTETICA_NO_EXPERIMENTAL');self.assertEqual(sel['candidato_RC25_auto_replan']['alpha'],1.2);self.assertIn(sel['candidato_RC25_auto_replan']['vmax'],['HIGH','MEDIUM']);self.assertGreaterEqual(sel['optimo_virtual']['distancia_frontal_pred_m'],.1)
   with self.assertRaises(ValueError):validate(fixture(),sel,p)
   # Test validation logic with an in-memory mock of a frozen experimental selection, never exported as evidence.
   sel['modo']='EXPERIMENTAL';c=sel['candidato_RC25_auto_replan'];v=fixture().iloc[:5].copy();v['order_id']=[f'TEST_VALID_{i}' for i in range(5)];v['campaign']='validation';v['vmax']=c['vmax'];v['vmax_m_s']=c['vmax_m_s'];v['alpha']=c['alpha'];v.loc[v.index[0],'success']=0;r=validate(v,sel,p);self.assertEqual(r['n'],5);self.assertEqual(r['exitos_sin_colision'],4)
   v.loc[v.index[0],'order_id']=sel['ids_factoriales'][0];self.assertRaises(ValueError,validate,v,sel,p)
 def test_incomplete(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);s=evaluate(fixture().iloc[:-1],p,reviewed=True,synthetic=True);self.assertEqual(s['estado'],'BLOQUEADO');self.assertFalse((p/'malla_400.csv').exists())
 def test_no_comparability(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);s=evaluate(fixture(),p,synthetic=True);self.assertEqual(s['estado'],'BLOQUEADO');self.assertTrue((p/'cv_metricas.csv').exists());self.assertFalse((p/'seleccion.json').exists())
 def test_mixed_config(self):
  with tempfile.TemporaryDirectory() as d:
   f=fixture();f.loc[0,'configuration_id']='OTRA';s=evaluate(f,Path(d),reviewed=True,synthetic=True);self.assertIn('configuration_id',s['motivo'])
 def test_infeasible(self):
  with tempfile.TemporaryDirectory() as d:
   f=fixture();f['min_front_m']=.05;s=evaluate(f,Path(d),reviewed=True,synthetic=True);self.assertEqual(s['estado'],'SIN_SOLUCION_FACTIBLE');self.assertIsNone(json.loads((Path(d)/'seleccion.json').read_text())['optimo_virtual'])
if __name__=='__main__':unittest.main()
