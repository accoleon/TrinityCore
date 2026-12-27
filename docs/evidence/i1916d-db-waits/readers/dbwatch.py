"""Once a second, from the slice's own MySQL: lock waits with both statements, statements running over 200 ms, open transactions over 1 s; InnoDB status when a wait shows. dbwatch.py CONTAINER SECONDS OUT"""
import subprocess,sys,time,json
c,secs,out=sys.argv[1],float(sys.argv[2]),sys.argv[3]
p=subprocess.Popen(['docker','exec','-i','-e','MYSQL_PWD=trinitycore',c,'mysql','-uroot','-N','-B','--unbuffered','--force'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,bufsize=1)
def q(sql):
    p.stdin.write(sql+";\nSELECT '#end';\n"); p.stdin.flush(); r=[]
    for l in p.stdout:
        l=l.rstrip('\n')
        if l=='#end': return r
        r.append(l)
    raise SystemExit('mysql ended')
q("UPDATE performance_schema.setup_consumers SET ENABLED='YES' WHERE NAME IN ('events_waits_current','events_statements_history','events_statements_history_long')")
WAIT="""SELECT r.trx_mysql_thread_id,TIMESTAMPDIFF(MICROSECOND,r.trx_wait_started,NOW(6)) DIV 1000,LEFT(REPLACE(IFNULL(r.trx_query,''),'\\n',' '),160),l.OBJECT_NAME,l.LOCK_MODE,b.trx_mysql_thread_id,b.trx_started,b.trx_rows_locked,LEFT(REPLACE(IFNULL(b.trx_query,(SELECT h.SQL_TEXT FROM performance_schema.events_statements_history h JOIN performance_schema.threads t ON t.THREAD_ID=h.THREAD_ID WHERE t.PROCESSLIST_ID=b.trx_mysql_thread_id ORDER BY h.EVENT_ID DESC LIMIT 1)),'\\n',' '),160) FROM performance_schema.data_lock_waits w JOIN information_schema.innodb_trx r ON r.trx_id=w.REQUESTING_ENGINE_TRANSACTION_ID JOIN information_schema.innodb_trx b ON b.trx_id=w.BLOCKING_ENGINE_TRANSACTION_ID JOIN performance_schema.data_locks l ON l.ENGINE_LOCK_ID=w.REQUESTING_ENGINE_LOCK_ID"""
SLOW="""SELECT t.PROCESSLIST_ID,s.TIMER_WAIT DIV 1000000000,IFNULL(t.PROCESSLIST_STATE,''),IFNULL((SELECT GROUP_CONCAT(w.EVENT_NAME) FROM performance_schema.events_waits_current w WHERE w.THREAD_ID=s.THREAD_ID),''),LEFT(REPLACE(s.SQL_TEXT,'\\n',' '),160) FROM performance_schema.events_statements_current s JOIN performance_schema.threads t USING(THREAD_ID) WHERE s.END_EVENT_ID IS NULL AND s.TIMER_WAIT>200000000000 AND t.PROCESSLIST_ID<>CONNECTION_ID()"""
DONE="""SELECT THREAD_ID,TIMER_WAIT DIV 1000000000,LOCK_TIME DIV 1000000000,LEFT(REPLACE(SQL_TEXT,'\\n',' '),160) FROM performance_schema.events_statements_history_long WHERE TIMER_WAIT>100000000000 AND TIMER_END>(SELECT MAX(TIMER_END)-1200000000000 FROM performance_schema.events_statements_history_long)"""
TRX="SELECT trx_mysql_thread_id,TIMESTAMPDIFF(SECOND,trx_started,NOW()),trx_rows_locked,LEFT(IFNULL(trx_query,''),100) FROM information_schema.innodb_trx WHERE trx_started<NOW()-INTERVAL 1 SECOND"
end=time.time()+secs
with open(out,'a',buffering=1) as f:
    while time.time()<end:
        t=time.time(); row={'t':round(t,2)}
        for k,s in (('wait',WAIT),('slow',SLOW),('done',DONE),('trx',TRX)):
            r=q(s)
            if r: row[k]=r
        if row.get('wait'): row['innodb']='\n'.join(q('SHOW ENGINE INNODB STATUS')).replace('\\n','\n')[:6000]
        row['ms']=round((time.time()-t)*1000)
        f.write(json.dumps(row)+'\n'); time.sleep(max(0,1-(time.time()-t)))
p.stdin.close()
