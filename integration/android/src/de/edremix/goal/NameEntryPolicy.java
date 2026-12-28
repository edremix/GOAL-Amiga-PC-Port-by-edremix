package de.edremix.goal;
final class NameEntryPolicy {
 static final int MAX=19;
 static String normalize(String s){
  s=s.replace("ä","ae").replace("ö","oe").replace("ü","ue").replace("Ä","Ae").replace("Ö","Oe").replace("Ü","Ue").replace("ß","ss");
  return java.text.Normalizer.normalize(s,java.text.Normalizer.Form.NFD).replaceAll("\\p{M}+","").trim();
 }
 static boolean supported(String s){
  if(s.isEmpty()||s.length()>MAX)return false;
  String allowed=" -.0123456789abcdefghijklmnopqrstuvwxyz";
  for(int i=0;i<s.length();i++){char c=Character.toLowerCase(s.charAt(i));if(allowed.indexOf(c)<0)return false;}return true;
 }
}
