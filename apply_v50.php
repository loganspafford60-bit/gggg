<?php
// Run from server root. Adds getLevelRewards.php and raises reward cap to 9,999,999.
chdir(__DIR__);
$f='incl/lib/rewardLib.php';
if(file_exists($f)){$s=file_get_contents($f);copy($f,$f.'.v50bak');file_put_contents($f,str_replace('MAX_AMOUNT = 99999;','MAX_AMOUNT = 9999999;',$s));echo "cap raised\n";}
file_put_contents('getLevelRewards.php','<?php
chdir(__DIR__."/incl/levels");
include "../lib/connection.php";
$id=(int)($_GET["levelID"]??0);
$q=$db->prepare("SELECT rewardID,rewardAmount FROM levelRewards WHERE levelID=:l");
$q->execute([":l"=>$id]);
$o=[];foreach($q->fetchAll() as $r)$o[]=$r["rewardID"]."=".$r["rewardAmount"];
echo implode(",",$o);
');
echo "done\n";
