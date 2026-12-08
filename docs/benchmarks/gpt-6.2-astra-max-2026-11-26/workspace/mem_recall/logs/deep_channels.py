class PassageTranslation:
    """Estimate word translations from two fields of the same incoming document.

    Titles and opening clauses act as short descriptions. The latent alignment
    assigns each description term to words in the rest of that document.
    """
    def __init__(self,bank):
        pairs = []
        co = defaultdict(Counter)
        maxdocs = 16500 if bank.zh else 6500
        order = heapq.nsmallest(min(maxdocs,bank.n),range(bank.n),key=bank.fingerprint.__getitem__)
        vocab = {w for w,p in bank.post.items() if len(w)>1 and 2<=len(p)<=.35*bank.n}
        for i in order:
            body = bank.body[i]
            if bank.zh:
                chunks = re.split(r"[.!?。！？；：，,\n]+",body)
                left = ""
                for j,chunk in enumerate(chunks):
                    left += chunk
                    if len(left)>=11:
                        break
                right = "".join(chunks[j+1:])
                if not right:
                    cut = max(4,len(body)//3)
                    left,right = body[:cut],body[cut:]
            else:
                left,_,right=body.partition("\n")
            if not right: continue
            def salient(text,k):
                tf=Counter(w for w in bank.tokenize(text) if w in vocab)
                return heapq.nlargest(k,tf,key=lambda w:(bank.idf[w]**.75*(1+math.log(tf[w])),w))
            query = salient(left,10)
            words = salient(right,22)
            if not query or not words: continue
            pairs.append((query,words))
            for w in query:
                co[w].update(words)
        table = {}
        for w,hits in co.items():
            ranked = [(t,n) for t,n in hits.items() if t==w or n>=2]
            ranked.sort(key=lambda x:x[1]*bank.idf[x[0]]**.85,reverse=True)
            if ranked:
                table[w] = {t:.3 if t==w else n/(5+len(bank.post[t])) for t,n in ranked[:64]}
        del co
        for _ in range(3):
            counts = {w:dict.fromkeys(tt,0.0) for w,tt in table.items()}
            total = Counter()
            for query,words in pairs:
                for w in query:
                    tt = table.get(w)
                    if not tt: continue
                    hits = [(t,tt[t]) for t in words if t in tt]
                    norm = .005+sum(p for _,p in hits)
                    for t,p in hits:
                        v = p/norm
                        counts[w][t] += v
                        total[t] += v
            table = {w:{t:(v+(2 if t==w else .04))/(total[t]+2) for t,v in tt.items()} for w,tt in counts.items()}
        self.words = {}
        for w,tt in table.items():
            choices=[(t,p*len(bank.post[t])**.4) for t,p in tt.items() if t!=w]
            head=heapq.nlargest(12,choices,key=lambda x:(x[1],x[0]))
            tot=sum(v for _,v in head)
            if tot:
                self.words[w]=[(t,v/tot) for t,v in head]

    def score(self,bank,q):
        query = bank.qweights(q)
        weights = Counter()
        for w,f in query.items():
            for t,p in self.words.get(w,()):
                weights[t] += f*p*(.5+bank.idf[w])/(.5+bank.idf[t])
        scores=[0.0]*bank.n
        bank.add_scores(scores,weights)
        return scores


def query_likelihood(bank,q):
    """Dirichlet query likelihood with the empirical term-frequency background."""
    if bank.zh:
        clean=ZH_QUERY_SHELL.sub(" ",q)
        query=Counter(bank.segments(clean)+english(clean))
    else:
        query=bank.qweights(EN_QUERY_SHELL.sub(" ",q))
    scores = [0.0]*bank.n
    total=bank.total_length or 1
    mu=2.1*total/max(1,bank.n)
    mass=0
    for w,weight in query.items():
        if not w: continue
        posting=bank.span_postings(w) if bank.zh and not w.isascii() else bank.post.get(w,())
        if not posting: continue
        cf=bank.background_tf.get(w)
        if cf is None:
            cf=sum(v&255 for v in posting)
            bank.background_tf[w]=cf
        prior=total/(mu*cf)
        weight=min(2,weight)*(.58 if bank.zh and len(w)==1 else 1)
        mass+=weight
        for v in posting:
            scores[v>>8]+=weight*math.log1p(prior*(v&255))
    return [max(0,s-mass*math.log1p(l/mu)) for s,l in zip(scores,bank.length)]


def query_coverage(bank,q):
    terms = [w for w in bank.segments(ZH_QUERY_SHELL.sub(" ",q))+english(q) if w]
    scores = [0.0]*bank.n
    for w in set(terms):
        p = bank.post.get(w,()) if w.isascii() else bank.span_postings(w)
        value = math.log((bank.n+1)/(len(p)+.5))
        for v in p:
            scores[v>>8]+=value
    return scores


