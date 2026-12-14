import unittest,tempfile,csv,copy
from pathlib import Path
from evaluar import evaluate,read,REQ

def fixtures():
 rows=[];manifest=[];sim=[]
 for i in range(10):
  m=dict(pair_id=f'P{i}',scenario_id=f'TEST_S{i}',baseline_id=f'TEST_B{i}',optimized_id=f'TEST_O{i}',evidence_note='FICTICIO — prueba de software');manifest.append(m)
  for k,oid,t,v,a,p in [('baseline',m['baseline_id'],100,.14187874,1.,'MEDIUM'),('optimized',m['optimized_id'],80,.17253999,1.2,'HIGH')]:
   r=dict(order_id=oid,origin='A4',destination='D2',scenario_id=m['scenario_id'],campaign=k,configuration_id='TEST_PROTOCOL',firmware='TEST_FW',quality='eligible',metrics_complete=1,fuzzy_active=1,collision=0,success=1,replans=2,time_s=t,min_front_m=.15,distance_source='filtered_front',vmax=p,vmax_m_s=v,alpha=a,stop_mm=120);rows.append(r);sim.append({**r,'pair_id':m['pair_id'],'domain':'simulation','source':'FICTICIO','sim_version':'TEST_SIM','time_s':t-5})
 return rows,manifest,sim
class Test(unittest.TestCase):
 def setUp(self):self.temp=tempfile.TemporaryDirectory();self.out=Path(self.temp.name);self.r,self.m,self.s=fixtures()
 def tearDown(self):self.temp.cleanup()
 def runit(self,**kw):return evaluate(self.r,self.m,self.out,synthetic=True,**kw)
 def test_empty(self):self.r=[];self.assertEqual(self.runit()['estado'],'BLOQUEADO');self.assertFalse((self.out/'impacto.csv').exists())
 def test_success(self):
  result=self.runit(reviewed=True,sim=self.s);self.assertEqual(result['parejas_tiempo_validas'],10);self.assertEqual(result['ahorro_medio_s'],20);self.assertEqual(result['simulacion'],'COMPARACION_DISPONIBLE');data=read(self.out/'impacto.csv',['metrica','mejora_pct']);self.assertEqual(float(data[0]['mejora_pct']),20);self.assertTrue((self.out/'sim_real.png').exists())
 def test_failure_kept(self):
  self.r[1].update(success=0,collision=1,time_s=2);result=self.runit(reviewed=True);self.assertEqual(result['parejas_tiempo_validas'],9);d={r['criterio']:r for r in read(self.out/'criterios.csv',['criterio','valor'])};self.assertEqual(d['cero_colisiones_optimizado']['valor'],'1.0');self.assertEqual(d['exito_optimizado_ge_80_pct']['valor'],'0.9')
 def test_unknown_collision(self):self.r[1]['collision']='';self.assertEqual(self.runit(reviewed=True)['estado'],'BLOQUEADO')
 def test_mismatch(self):self.r[1]['scenario_id']='OTHER';self.assertEqual(self.runit(reviewed=True)['estado'],'BLOQUEADO')
 def test_duplicate(self):self.r[1]['order_id']=self.r[0]['order_id'];self.assertRaises(ValueError,self.runit,reviewed=True)
 def test_reuse(self):self.m[1]=dict(self.m[0],pair_id='OTHER');self.assertEqual(self.runit(reviewed=True)['estado'],'BLOQUEADO')
 def test_no_confirmation(self):self.assertEqual(self.runit()['estado'],'BLOQUEADO')
 def test_d_mismatch(self):
  sel={'modo':'EXPERIMENTAL','candidato_RC25_auto_replan':{'vmax':'MEDIUM','vmax_m_s':.14187874,'alpha':1.2},'configuration_id':'TEST_PROTOCOL','firmware':'TEST_FW','distance_source':'filtered_front','stop_mm':120};self.assertEqual(self.runit(reviewed=True,selection=sel)['estado'],'BLOQUEADO')
 def test_sim_mismatch(self):self.s[0]['alpha']=1.2;self.assertTrue(self.runit(reviewed=True,sim=self.s)['simulacion'].startswith('NO_COMPARABLE'));self.assertFalse((self.out/'sim_real.csv').exists())
 def test_d_match(self):
  sel={'modo':'EXPERIMENTAL','candidato_RC25_auto_replan':{'vmax':'HIGH','vmax_m_s':.17253999,'alpha':1.2},'configuration_id':'TEST_PROTOCOL','firmware':'TEST_FW','distance_source':'filtered_front','stop_mm':120};self.assertEqual(self.runit(reviewed=True,selection=sel)['estado'],'COMPARACION_DISPONIBLE')
if __name__=='__main__':unittest.main()
