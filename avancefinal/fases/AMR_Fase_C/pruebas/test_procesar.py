import sys,unittest,tempfile,csv,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from procesar import run,write,readcsv
class Tests(unittest.TestCase):
 def test_pipeline(self):
  # Synthetic fixtures exclusively for software regression testing.
  with tempfile.TemporaryDirectory() as t:
   p=Path(t);i=p/'input';i.mkdir();o=p/'out'
   base=dict(order_id='TEST1',origin='A4',destination='D2',vmax='HIGH',vmax_m_s=.17253999,alpha=1,time_s=50,min_front_m=.2,collision='0',replans=1,success=1,firmware='TEST',metrics_complete=1,campaign='factorial',scenario_id='TEST_SCENARIO',fuzzy_active=1,configuration_id='TEST_CONFIG')
   r2=dict(base,order_id='TEST2',collision='UNVERIFIED');r3=dict(base,order_id='TEST3',success=0);r4=dict(base,order_id='TEST4',time_s=20);r5=dict(base,order_id='TEST5',campaign='validation',alpha=.93)
   write(i/'orders_cbf.csv',[base,r2,r3,r4,r5],list(base));(i/'TEST1.json').write_text(json.dumps({'summary':base}));(i/'TEST4.json').write_text(json.dumps({'summary':dict(r4,time_s=21)}));(i/'partial.json').write_text(json.dumps({'order_id':'TEST6','legs':[]}))
   s=run(i,o);self.assertEqual(s['summaries_unique'],5);self.assertEqual(s['eligible'],3);self.assertEqual(s['factorial_eligible'],2);self.assertEqual(s['regression_candidates'],1);self.assertEqual(s['factorial_remaining'],25);self.assertEqual(s['partial_json'],1)
   rows={r['order_id']:r for r in readcsv(o/'ordenes_auditadas.csv')};self.assertIn('collision_unverified',rows['TEST2']['issues']);self.assertIn('conflicting_sources:time_s',rows['TEST4']['issues'])
if __name__=='__main__':unittest.main()
