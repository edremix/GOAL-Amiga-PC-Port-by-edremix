package de.edremix.goal;
public final class AchievementSessionPolicyTest {
 public static void main(String[] args){
  String key="0123456789abcdef0123456789abcdef";
  for(String good:new String[]{"tcp:1:"+key,"tcp:65535:"+key,"tcp:40123:"+key})if(!good.equals(AchievementSessionPolicy.validated(good)))throw new AssertionError("valid local session rejected");
  String[] bad={null,"","tcp:0:"+key,"tcp:65536:"+key,"tcp:-1:"+key,"tcp:999999999:"+key,"http://example.com", "tcp:example.com:123:"+key,"/tmp/pipe","tcp:1:short","tcp:1:"+key+"\n","tcp:1:"+key+":extra","tcp:1:"+key.toUpperCase(),"tcp:1:"+new String(new char[161]).replace('\0','a')};
  for(String value:bad)if(!AchievementSessionPolicy.validated(value).isEmpty())throw new AssertionError("malformed session accepted");
  System.out.println("PASS: "+(bad.length+3)+" Android session input checks; only ephemeral local TCP channels accepted");
 }
}
