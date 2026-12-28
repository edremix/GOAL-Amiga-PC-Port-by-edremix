"""Map editorial profiles into the observed original Goal! attribute domains."""
from modern_profiles21 import kits,KITS,FIELDS,attributes as editorial_attributes
ATTRIBUTE_BOUNDS=[(114,196),(112,200),(114,192),(23,187),(110,194),(80,191),(100,192),(10,197)]
def attributes(player,featured=False):
 editorial_attributes(player,featured)
 profile=player['goal_profile'];values=profile['scale_0_99']
 encoded=[lo+round(values[field]*(hi-lo)/99) for field,(lo,hi) in zip(FIELDS,ATTRIBUTE_BOUNDS)]
 assert all(lo<=value<=hi for value,(lo,hi) in zip(encoded,ATTRIBUTE_BOUNDS))
 profile['bytes']=encoded;profile['encoding']='0.24 observed original per-attribute ranges; no out-of-domain values'
 return encoded
