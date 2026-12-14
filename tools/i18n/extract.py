import re,glob,json,sys
files=sorted(f for f in glob.glob('src/dusk/ui/*.cpp')+glob.glob('src/dusk/ui/*.hpp') if 'editor.cpp' not in f)
# token stream of string literals, joining adjacent ones (C++ concatenation)
tok=re.compile(r'R"([^(\s]*)\((.*?)\)\1"|"((?:[^"\\\n]|\\.)*)"|(//[^\n]*)|(/\*.*?\*/)|(\S)',re.S)
skipctx=re.compile(r'(Log\.\w+|DuskLog\.\w+|dklog|LOG|assert\w*|GetElementById|SetAttribute|HasAttribute|RemoveAttribute|SetClass|SetPseudoClass|getenv|fopen|GetAttribute|QuerySelector\w*|listen|CreateElement|AppendChildTag|Register|SetProperty|RemoveProperty|IsClassSet|GetElementsByTagName|add_event|Element\w*)\s*\($')
def unesc(s): 
    return bytes(s,'utf-8').decode('unicode_escape').encode('latin-1').decode('utf-8') if '\\' in s else s
out={}
for f in files:
    src=open(f,encoding='utf-8').read()
    toks=list(tok.finditer(src))
    i=0
    while i<len(toks):
        m=toks[i]
        if m.group(3) is not None or m.group(2) is not None:
            start=m.start()
            parts=[]
            j=i
            while j<len(toks) and (toks[j].group(3) is not None or toks[j].group(4) or toks[j].group(5)):
                if toks[j].group(3) is not None: parts.append(toks[j].group(3))
                j+=1
            if m.group(2) is not None: parts=[m.group(2)]; j=i+1
            ctx=src[max(0,start-60):start].rstrip()
            i=j
            if m.group(2) is not None: continue  # raw strings: RML documents/markup, handled separately
            if skipctx.search(ctx): continue
            s=''.join(parts)
            try: s=unesc(s)
            except Exception: pass
            # split on tags into text segments
            for seg in re.split(r'<[^>]*>',s):
                t=seg.strip()
                if not re.search(r'[A-Za-z]{2}',t): continue
                if re.fullmatch(r'[a-z0-9_\-\.:/#\[\]=]+',t): continue
                if re.fullmatch(r'[a-z0-9_]+',t): continue
                if t.startswith(('sdmc:','romfs:','http','res/')): continue
                out.setdefault(t,f)
        else: i+=1
json.dump(out,open(sys.argv[1],'w'),indent=0,ensure_ascii=False)
print(len(out), sum(len(s.split()) for s in out))
