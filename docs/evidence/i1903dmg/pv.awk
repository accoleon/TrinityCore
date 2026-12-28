# plain Black Powder hits by potion number: median in the potion's 30 s with the Dance down / up
$2!="damage"{ if($3==185422){d=($2!="removebuff")} if($3==121471){b=($2!="removebuff")} if($3==1236994&&$2=="applybuff"){u=$1;i++} next}
$3==319175&&$4<1.3*$5{ w=(u&&$1<u+30)?"in":(u&&$1<u+90)?"after":""; if(w=="")next; k=i" "w" dance="d" blades="b; n[k]++; s[k]+=$4 }
END{for(k in n)print "log potion",k,"n",n[k],"mean plain",int(s[k]/n[k])}
