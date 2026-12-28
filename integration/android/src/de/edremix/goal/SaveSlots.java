package de.edremix.goal;
final class SaveSlots {
 static String name(boolean modern,int slot){
  if(slot<0||slot>=5)throw new IllegalArgumentException("Speicherplatz");
  return "Spielstand"+(modern?"-2026":"")+(slot==0?"":"-"+(slot+1))+".goal";
 }
}
