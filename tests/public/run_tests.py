#!/usr/bin/env python3
"""Selected public host regressions. No hardware access."""
import importlib.util,json,os,subprocess,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def main():
 for name in ('run_stock_pg.py','run_functional_storage.py','run_office_save_regression.py'):
  subprocess.run(['python3',str(ROOT/'tests/k8_storage'/name)],cwd=ROOT,check=True)
 spec=importlib.util.spec_from_file_location('schemes',ROOT/'util/k8_rgb_schemes.py')
 module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
 data=module.configuration()
 assert len(data['layout'])==87
 for name in data['schemes']:
  colours,brightness=module.plan(data,name)
  assert len(colours)==87 and 0<=brightness<=255
  assert all(len(c)==3 for c in colours)
  assert len(module.report(bytes((9,1,86,0,255,255))))==65
 print('Public host regressions passed; no USB device opened.')
if __name__=='__main__':main()
