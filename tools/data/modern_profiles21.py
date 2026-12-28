"""Editorial Goal! profiles. No claim of official/licensed player ratings."""
import hashlib,re
# Palette indices and six design types are the original Goal! kit editor format.
# 0 plain, 1 stripes, 2 hoops, 3 contrasting sleeves, 4 halves, 5 diagonal.
KITS={
 'Real Madrid':(4,4,0),'FC Barcelona':(9,1,1),'Atletico Madrid':(4,9,1),
 'Athletic Club':(9,4,1),'Villarreal':(12,12,0),'Manchester City':(2,4,0),
 'Arsenal':(9,4,3),'Liverpool':(9,9,0),'Chelsea':(1,1,0),
 'Manchester United':(9,7,0),'Newcastle United':(4,7,1),'Aston Villa':(8,2,3),
 'Tottenham':(4,1,0),'Bayern Munich':(9,9,0),'Borussia Dortmund':(12,7,0),
 'Bayer Leverkusen':(9,7,0),'RB Leipzig':(4,9,3),'Eintracht Frankfurt':(7,9,1),
 'Inter Milan':(1,7,1),'AC Milan':(9,7,1),'Juventus':(4,7,1),'Napoli':(2,4,0),
 'AS Roma':(8,12,0),'Atalanta':(1,7,1),'Paris Saint-Germain':(1,9,0),
 'Marseille':(4,2,0),'AS Monaco':(9,4,5),'Benfica':(9,4,0),'FC Porto':(1,4,1),
 'Sporting CP':(4,15,2),'PSV Eindhoven':(9,4,1),'Galatasaray':(12,9,4)}
FIELDS=['pace','stamina','aggression','resilience','passing','shooting','tackling','keeping']
# These are editorial profiles, calibrated to the original engine. Four public
# EA pages informed the pace/shooting/pass contrasts, not a bulk ratings import.
STARS={
 'Mbappe':(96,83,61,77,80,91,29,9),'Haaland':(87,80,88,93,71,92,47,9),
 'Yamal':(86,78,40,61,87,84,38,8),'Kane':(65,80,70,84,85,94,47,8),
 'Vinicius':(95,84,48,69,82,86,30,8),'Bellingham':(80,92,78,86,87,85,79,8),
 'Valverde':(88,96,77,86,88,83,82,8),'Rodrygo':(88,79,43,67,81,85,35,8),
 'Pedri':(77,87,55,65,91,73,73,8),'Raphinha':(91,88,66,68,84,88,52,8),
 'Saka':(88,86,54,73,85,85,55,8),'Rice':(75,94,78,85,86,70,89,8),
 'Odegaard':(72,87,58,65,92,79,67,8),'Saliba':(82,82,75,89,76,38,91,8),
 'Salah':(89,85,55,75,83,90,43,8),'Wirtz':(81,83,45,64,90,83,51,8),
 'Isak':(86,79,48,77,77,87,31,8),'Van Dijk':(77,82,81,94,75,58,91,8),
 'Palmer':(78,79,42,66,89,87,46,8),'Caicedo':(79,91,84,83,79,51,87,8),
 'Bruno Fernandes':(73,91,74,74,92,84,68,8),'Guimaraes':(73,89,82,81,87,71,81,8),
 'Watkins':(86,89,62,79,76,85,43,8),'Solanke':(79,86,72,84,72,83,45,8),
 'Musiala':(86,82,46,66,87,85,51,8),'Olise':(86,80,42,68,89,86,44,8),
 'Kimmich':(69,94,84,74,90,69,85,8),'Guirassy':(76,78,70,90,67,87,38,8),
 'Adeyemi':(95,78,48,67,72,80,36,8),'Grimaldo':(79,87,65,67,88,78,76,8),
 'Schick':(72,75,60,85,70,87,32,8),'Nusa':(90,75,41,61,76,78,32,8),
 'Yildiz':(84,77,42,69,82,82,33,8),'Lautaro':(82,87,85,86,78,88,50,8),
 'Thuram':(88,83,69,90,74,85,42,8),'Calhanoglu':(65,84,71,72,90,81,75,8),
 'Leao':(94,78,42,83,80,85,28,8),'Pulisic':(88,82,47,64,82,84,42,8),
 'Modric':(64,77,54,61,92,74,68,8),'McTominay':(77,91,82,90,74,82,78,8),
 'De Bruyne':(65,76,67,74,92,84,61,8),'Dybala':(75,70,40,58,87,87,33,8),
 'Soule':(83,76,38,61,82,79,32,8),'De Ketelaere':(79,79,54,76,82,82,48,8),
 'Dembele':(92,79,42,64,84,88,35,8),'Vitinha':(78,91,61,64,91,75,75,8),
 'Kvaratskhelia':(87,84,55,73,84,85,43,8),'Greenwood':(86,77,42,74,78,85,32,8),
 'Akliouche':(82,78,44,64,82,77,47,8),'Pavlidis':(78,83,69,83,74,85,35,8),
 'Samu':(84,79,74,92,65,83,35,8),'Hjulmand':(71,89,85,84,79,58,85,8),
 'Trincao':(83,79,40,66,82,81,38,8),'Saibari':(84,85,62,81,83,81,63,8),
 'Osimhen':(91,85,78,88,65,88,39,8),'Sane':(90,76,40,67,82,83,34,8),
 'Alvarez':(86,88,68,73,82,87,51,8),'Griezmann':(75,82,63,70,87,87,67,8),
 'Nico Williams':(94,81,40,67,79,80,36,8),'Oihan Sancet':(78,78,58,77,82,82,51,8),
 'Gerard Moreno':(71,74,60,76,83,85,42,8),
 'Courtois':(49,66,32,86,71,18,21,92),'Donnarumma':(52,67,35,89,66,18,24,90),
 'Alisson':(58,70,40,85,78,20,23,90),'Neuer':(57,65,42,81,84,23,25,87),
 'Maignan':(58,70,42,84,79,20,24,89),'Sommer':(47,68,30,73,76,17,20,86),
 'Oblak':(45,67,34,85,65,18,22,88),'Svilar':(52,68,36,79,68,18,22,85)}
def kits(club):
 home=KITS[club];away=(7,7,0) if home[0] in (4,12) else (4,4,0)
 return list(home+away)
def attributes(player,featured=False):
 role=player['role'];name=player['ascii'];matches=player.get('matches',0)
 base={'Goalkeepers':[53,65,36,76,64,20,25,76],'Defenders':[71,78,70,81,70,44,79,8],'Midfielders':[75,81,60,73,80,65,65,8],'Forwards':[81,76,50,72,72,79,35,8]}[role]
 # Small deterministic differences; observed European appearances distinguish
 # established players from less-used reserves. This is an estimate, not live form.
 shift=(3 if featured else -3)+(2 if matches>=6 else 0)
 seed=hashlib.sha256(name.encode()).digest()
 values=[max(5,min(94,v+(shift if i not in (2,7) else 0)+seed[i]%5-2)) for i,v in enumerate(base)]
 if role=='Goalkeepers':values[7]=min(92,base[7]+shift)
 for fragment,profile in STARS.items():
  if re.search(r'\b'+re.escape(fragment)+r'\b',name,re.I):values=list(profile);break
 # Store eight bytes in decoded TMS order: pace/stamina/aggression/resilience,
 # passing/shooting/tackling/keeping. Keep the engine away from byte overflow.
 encoded=[max(30,min(220,20+2*v)) for v in values]
 player['goal_profile']={'scale_0_99':dict(zip(FIELDS,values)),'bytes':encoded,'kind':'editorial estimate'}
 return encoded
