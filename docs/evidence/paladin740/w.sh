# usage: w "<lua>" ; sends one .wth eval to Andra on slice-i740 and prints the reply (the same reply line lands in Server.log as `WTH reply ... ok=1`)
w(){ /home/accoleon/wowmidnight/tools/observe/observe slice-i740 wth eval Andra "$1"; }
