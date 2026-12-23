import re,subprocess,sys
src=open('/home/accoleon/wowmidnight/stacks/active/i2083a/tree/src/server/game/Bots/BotEventLog.cpp').read()
a=src.index('#define BOT_TOTALS_COLS'); b=src.index('constexpr std::size_t EVENT_CELLS')
s=src[a:b]; s=s[:s.index('/// A typed table: its columns')]
out=subprocess.run(['cpp','-P'],input=s,capture_output=True,text=True,check=True).stdout
m=re.search(r'SCHEMA_SQL\s*=(.*);',out,re.S)
import ast
sql=''.join(ast.literal_eval(t) for t in re.findall(r'"(?:\\.|[^"\\])*"',m.group(1)))
sys.stdout.write(sql)
