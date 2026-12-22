#!/bin/bash
exec python3 -c "import sys; sys.path.insert(0,'/tmp/i1903fd'); sys.argv=sys.argv[1:]; import runpy; runpy.run_path('/tmp/i1903fd/'+sys.argv[0],run_name='__main__')" "$@"
