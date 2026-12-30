# Counts chords, moves and loops per genre in the Sheet Sage copy of the Hooktheory charts. Results: docs/genre-chords.md
# Data (CC BY-NC-SA 3.0, not kept here): hooktheory/Hooktheory.json.gz in https://github.com/chrisdonahue/sheetsage-data
# Run: python3 analyse.py Hooktheory.json.gz ["Dubstep" ...]
# T picks the tracks for each genre by hand. "*" takes every charted song by that artist. Sus chords are written 10~.
import gzip,json,collections,sys,re
C=collections.Counter
A='above-and-beyond'
T={
'Progressive house':{
 'deadmau5':'there-might-be-coffee jaded october finished-symphony right-this-second faxing-berlin imaginary-friends slip your-ad-here all-i-have avaritia brazil saved suckfest9001 suite-03 arguru clockwork alone-with-you snowcone monophobia ghosts-n-stuff i-remember strobe some-chords maths the-veldt hypnocurrency raise-your-weapon---madeon-remix',
 'deadmau5-and-kaskade':'*','deadmau5-and-wolfgang-gartner':'*','deadmau5---wolfgang-gartner':'*','eric-prydz':'pjanoo generate tether-ft-chvrches opus','kaskade':'*','sasha':'xpander',
 A:'you-got-to-go sun-and-moon sun-in-your-eyes tightrope-feat-marty-longstaff always',A+'-feat-alex-vargas':'*','axwell':'*','axwell-and-ingrosso':'*','sebastian-ingrosso-and-alesso':'*','sebastian-ingrosso-and-tommy-trash':'*','steve-angello':'*','swedish-house-mafia':'*',
 'alesso':'clash heroes sweet-escape if-it-wasnt-for-you cool-feat-roy-english under-control save-the-world-remix','alesso-and-dirty-south':'*','alesso-feat-matthew-koma':'*','calvin-harris-alesso':'*','avicii':'x-you two-million speed---burn-and-lotus-f1-team-mix dear-boy fade-into-darkness levels silhouettes the-nights wake-me-up waiting-for-love talk-to-myself','avicii---sebastien-drums':'*','avicii-vs-nicky-romero':'*','dirty-south':'*','michael-calfan':'resurrection---axwells-recut-club-version','matt-lange':'*','matt-lange-vs-gareth-emery':'*','bt':'forget-me---michael-cassette-remix',
 'zedd':'stars-come-out clarity spectrum---arty-remix spectrum-feat-matthew-koma spectrum find-you stay-the-night','nicky-romero':'*','nicky-romero-and-krewella':'*','nicky-romero-and-vicetone':'*','nicky-romero-vs-volt-and-state':'*','audien':'*','audien-and-arty':'*','audien-feat-ruby-prophet':'*','hardwell':'mad-world follow-me encoded mad-word we-are-legends','hardwell-and-matthew-koma':'*','hardwell-ft-mitch-crown':'*','martin-garrix-and-third-party':'*','project-46':'*','mat-zo':'superman pyramid-scheme the-lost lucid-dreams bipolar frequency-flyer sinful-ft-i-see-monstas its-yours 24-hours','mat-zo-and-arty':'*','mat-zo-and-porter-robinson':'*','mat-zo-feat-linnea-schossow':'*','arty':'around-the-world when-i-see-you flashback zara open-space stronger','arty---mat-zo':'*','arty-and-matisse-and-sadko':'*','arty-feat-chris-james':'*','morgan-page':'*','morgan-page-ft-lissie':'*','grum':'cant-shake-this-feeling','otto-knows':'million-voices','rufus-du-sol':'*'},
'Tech house':{'gorgon-city':'*','oliver-heldens':'*','tiesto---oliver-heldens':'*','tchami':'*','don-diablo':'cutting-shapes save-a-little-love','don-diablo-and-khrebto':'*','don-diablo-feat-emeni':'*','duke-dumont':'wont-look-back ocean-drive','james-hype-feat-craig-david':'*','route-94':'*'},
'Dubstep':{'skrillex':'first-of-the-year cinema-remix breakn-a-sweat bangarang-feat-sirah kyoto-feat-sirah scary-monsters-and-nice-sprites kill-everybody','rusko':'*','zomboy':'*','nero':'promises---skrillex-nero-remix promises me-and-you the-disease-called-love must-be-the-feeling the-thrill','zeds-dead':'*','feed-me-and-kill-the-noise':'*','kill-the-noise':'*','knife-party':'centipede bonfire 404 tourniquet baghdad destroy-them-with-lazers suffer','modestep':'*','razihel-and-virtual-riot':'*','virtual-riot':'*','noisestorm':'breakdown barracuda sentinel','pegboard-nerds':'*','pegboard-nerds-and-tristam':'*','spag-heddy':'*','mt-eden':'*','skream':'*','benga':'*','excision':'*','datsik':'*','flux-pavilion':'*'},
'Melodic dubstep':{'seven-lions':'*','seven-lions-feat-kerli':'*','illenium':'*','said-the-sky-and-illenium':'*','xilent':'*','mitis':'*','au5':'*','adventure-club':'*','flux-pavilion':'*','jason-ross':'*','krewella':'alive enjoy-the-ride one-minute live-for-the-night human','gryffin-and-illenium':'*','fractal':'*','ferry-corsten':'beautiful---seven-lions-remix','infected-mushroom':'fields-of-grey---au5-remix','virtual-riot':'never-let-me-go lunar'},
'House':{'daft-punk':'fall arena digital-love voyager superheroes around-the-world crescendolls high-life phoenix da-funk revolution-909 burnin one-more-time face-to-face','stardust':'*','crystal-waters':'*','mr-fingers':'*','frankie-knuckles':'*','inner-city':'*','modjo':'*','cassius':'*','disclosure':'white-noise-feat-alunageorge together voices-ft-sasha-keable help-me-lose-my-mind-feat-london-grammar omen-ft-sam-smith holding-on-ft-gregory-porter latch january-feat-jamie-woon ultimatum','alan-braxe---fred-falke':'*','alan-braxe-and-fred-falke':'*','duck-sauce':'*','moloko':'*','eric-prydz':'call-on-me','calvin-harris-and-disciples':'*','calvin-harris-and-dua-lipa':'*','calvin-harris-feat-sam-smith':'*','route-94':'*','gorgon-city':'*','galantis':'*'},
'Deep house':{'mr-fingers':'*','kygo':'stole-the-show firestone-ft-conrad-sewell','lost-frequencies':'*','dusky':'*','route-94':'*','klingande':'*','bakermat':'*','robin-schulz':'*','bonobo':'flutter noctuary'},
'Melodic techno':{'kolsch':'*','jon-hopkins':'*','max-cooper':'*','nathan-fake':'*'},
'Techno':{'underworld':'*','chemical-brothers':'*','the-chemical-brothers':'star-guitar swoon'},
'Trance':{'armin-van-buuren':'*','gaia---armin-van-buuren':'*','deadmau5---armin-van-buuren':'*','armin-van-buuren-sharon':'*','paul-van-dyk':'*','chicane-and-ferry-corsten':'*','ferry-corsten':'*','atb':'*','darude':'*','dash-berlin':'*','dash-berlin-and-jay-cosmic':'*','cosmic-gate-and-cary-brothers':'*','rank-1':'*','robert-miles':'*','binary-finary':'*','veracocha':'*','push':'*','paul-oakenfold':'*','ian-van-dahl':'*','solarstone':'*','john-ocallaghan-ft-sarah-howells':'*','alice-deejay':'*','orjan-nilsen':'*','ilan-bluestone':'*','ilan-bluestone-and-jerome-isma-ae':'*','4-strings':'*','kyau-and-albert':'*','gareth-emery':'*','gareth-emery-and-ashley-wallbridge':'*',A:'*','tiesto':'adagio-for-strings--original-by-samuel-barber- traffic','tiesto-and-allure':'*'},
'Psytrance':{'infected-mushroom':'*'},
'Hardstyle':{'headhunterz':'*','headhunterz-and-crystal-lake':'*','headhunterz-and-kshmr':'*','noisecontrollers-and-adele':'*','showtek-and-noisecontrollers':'*','da-tweekaz':'*','dimitri-vegas-like-mike-coone':'*','scooter':'*'},
'Drum & bass':{'pendulum':'girl-in-the-fire the-vulture fasten-your-seatbelts 9000-miles propane-nightmares the-other-side salt-in-the-wounds encoder showdown blood-sugar slam out-here under-the-waves crush witchcraft','netsky':'*','feint':'*','feint-':'*','culture-shock':'*','metrik':'*','delta-heavy':'*','sigma':'*','rudimental':'feel-the-love lay-it-all-on-me','seba':'*','technimatic':'*'},
'Liquid DnB':{'netsky':'*','feint':'*','technimatic':'*','seba':'*','rudimental':'feel-the-love'},
'UK garage':{'craig-david':'*','the-streets':'*','james-hype-feat-craig-david':'*'},
'Future bass':{'flume':'*','san-holo':'*','porter-robinson':'say-my-name lionhearted sad-machine sad-machine-cosmos-midnight-remix flicker language fresh-static-snow divinity goodbye-to-a-world fellow-feeling polygon-dust','porter-robinson-and-madeon':'*','madeon-and-porter-robinson':'*','marshmello':'*','louis-the-child':'*','louis-the-child-and-icona-pop':'*','wave-racer':'*','cashmere-cat':'*','lido':'*','lido-and-santell':'*','odesza':'*','rl-grime':'*','snakehips':'*','hayden-james':'*','grant':'*','snails-house':'*','rustie':'*','hudson-mohawke':'*','whethan-vs-oliver-tree':'*','ark-patrol':'*','mr-carmack':'*','tennyson-x-mr-carmack':'*','gryffin':'*','the-chainsmokers':'roses-ft-rozes dont-let-me-down-ft-daya closer-ft-halsey all-we-know','disclosure':'latch-lido-remix you-and-me---flume-remix'},
'Synthwave':{'kavinsky':'*','carpenter-brut':'*','com-truise':'*','mitch-murder':'*','home':'*','jan-hammer':'*','desire':'*','m83':'midnight-city we-own-the-sky reunion ok-pal oblivion'},
'Ambient':{'brian-eno':'*','boards-of-canada':'*','solar-fields':'*','hammock':'*','c418':'*','vangelis':'la-petite-fille-de-la-mer hymne','tangerine-dream':'*','global-communication':'*','aphex-twin':'xtal rhubarb heliosphan ageispolis avril-14th 4 alberto-balsam'},
}
d=json.load(gzip.open(sys.argv.pop(1)))
idx=collections.defaultdict(list)
for i,x in d.items():
    if x['annotations'].get('harmony'): idx[x['hooktheory']['artist']].append((x['hooktheory']['song'],i))
def cid(h,tonic):
    iv=h['root_position_intervals']; r=h['root_pitch_class']; s={0}; a=0
    for v in iv: a+=v; s.add(a%12)
    q='' if 4 in s else 'm' if 3 in s else 's'
    if q=='' and 8 in s and 7 not in s: q='aug'
    if q=='m' and 6 in s and 7 not in s: q='dim'
    ext='7' if (10 in s or 11 in s) else ''
    if 2 in s and q!='s': ext+='9'
    if q=='s': ext='sus'
    return (r-tonic)%12,q,ext or 'triad'
def sections(sel):
    for a,songs in sel.items():
        for s,i in idx.get(a,[]):
            if songs!='*' and s not in songs.split(): continue
            an=d[i]['annotations']; k=an['keys'][0]
            if len(an['keys'])>1: continue
            iv=k['scale_degree_intervals']; mn=iv[0]+iv[1]==3
            seq=[];ex=C()
            for h in an['harmony']:
                r,q,e=cid(h,k['tonic_pitch_class']); ex[e]+=1
                n=str(r)+('' if q=='s' else q)+('~' if q=='s' else '')
                if not seq or seq[-1]!=n: seq.append(n)
            yield a,s,mn,seq,ex,h['offset'],iv
def loop(q):
    n=len(q)
    if n>1 and q[0]==q[-1]: 
        for p in range(1,n):
            if all(q[j]==q[j%p] for j in range(n)): return tuple(q[:p])
        if n<=6: return tuple(q[:-1])
    for p in range(1,n+1):
        if all(q[j]==q[j%p] for j in range(n)): return tuple(q[:p])
def fold(l,mn): # major -> relative minor
    return l if mn else tuple(re.sub(r'^\d+',lambda m:str((int(m[0])+3)%12),c) for c in l)
def canon(l): return min(l[i:]+l[:i] for i in range(len(l)))
if __name__=='__main__':
    want=sys.argv[1:] or list(T)
    for g in want:
        S=list(sections(T[g])); songs={(a,s) for a,s,*_ in S}
        nm={x[:2] for x in S if x[2]}
        print(f'\n## {g}: {len(songs)} tracks {len(S)} sections; minor {len(nm)} major {len({x[:2] for x in S if not x[2]})}')
        ex=C(); 
        for x in S:
            t=sum(x[4].values()); 
            for e,n in x[4].items(): ex[e]+=n/t
        print(' ext',{e:round(100*n/len(S)) for e,n in ex.most_common()})
        ln=C(min(len(set(x[3])),6) for x in S); print(' distinct chords per section',sorted(ln.items()))
        for m in (True,False):
            use=collections.defaultdict(set); tr=collections.defaultdict(set); lp=collections.defaultdict(set)
            for a,s,mn,q,*_ in S:
                if mn!=m: continue
                for c in q: use[c].add((a,s))
                for c,e in zip(q,q[1:]): tr[c+'>'+e].add((a,s))
                l=loop(q)
                if len(l)<=6: lp[l].add((a,s))
            top=lambda D,n:', '.join(f'{" ".join(k) if isinstance(k,tuple) else k}={len(v)}' for k,v in sorted(D.items(),key=lambda z:-len(z[1]))[:n])
            print(' MIN' if m else ' MAJ','use:',top(use,14)); print('    moves:',top(tr,18)); print('    loops:',top(lp,14))
        lp=collections.defaultdict(set)
        for a,s,mn,q,*_ in S:
            l=loop(q)
            if len(l)<=6: lp[canon(fold(l,mn))].add((a,s))
        print(' folded:',', '.join(f'{" ".join(k)}={len(v)}' for k,v in sorted(lp.items(),key=lambda z:-len(z[1]))[:10]))
