"""Assemble the retained ablations into a self-contained candidate."""
from pathlib import Path

root=Path(__file__).resolve().parents[1]/"agents"/"submissions"
s=(root/"deep_candidate.py").read_text(encoding="utf8")


def replace_region(start,end,replacement):
    global s
    left=s.index(start)
    right=s.index(end,left)
    s=s[:left]+replacement+s[right:]


replace_region("FIRST_PERSON =","CLARIFY =","")
replace_region("MEDICAL_QUESTIONS =", "class FuzzyTerms:", "")
replace_region("        titles = [english(s) for s in bank.titles]", "    def related_words(", '''        self.title_docs = defaultdict(list)
        self.translations = {}
        for i,title in enumerate(bank.titles):
            for term in set(english(title)):
                self.title_docs[term].append(i)

''')
replace_region("    def references(self,", "class TopicIndex:", "\n")
s=s.replace("class PaperLinks:", "class TitleExpansion:").replace("PaperLinks(self)", "TitleExpansion(self)")
s=s.replace("Directed links from a paper's description to method names and related titles.", "Expand terms that occur in paper titles with words from their abstracts.")
replace_region("STORY_INTENTS =", "EVENT_STOP =", "")
replace_region("        if name == \"scidocs\" and self.graph:", "        if self.n >= 20 and name==\"nfcorpus\":", "")
s=s.replace("        self.centrality = []\n","")
replace_region("        self.profile = []", "    @staticmethod\n    def argument_terms",'''        self.average_chars = sum(map(len,self.body))/max(1,self.n) or 1

''')
replace_region("    def elastic_phrases(", "    def narrative_focus(", "")
replace_region("    def outline(", "    def chapter_support(", "")
replace_region("    def event_features(", "    def deep_adjust(", '''    def event_adjust(self,scores,q):
        peak = max(scores) or 1
        if self.name == "kmb":
            self.mix(scores,self.narrative_focus(q),.10,peak)
        elif self.name == "membench" and "how many" in q:
            self.mix(scores,self.count_evidence(q,scores),1.4,peak)
        elif self.name == "hive":
            self.mix(scores,self.chapter_support(q,scores),.23,peak)

''')
replace_region("    def rerank_rows(", "    def associations(", r'''    def rerank(self,q,pool,scores):
        """Rescore the shortlist using compact matches and evidence form."""
        name = self.name
        peak = max(scores) or 1
        avg = self.average_chars
        if name in {"scidocs","convomem","arguana"}:
            for i in pool:
                if name == "scidocs":
                    title = self.titles[i] or self.body[i].partition("\n")[0]
                    delta = .45/(1+len(set(english(title)))/9)
                else:
                    length = math.tanh(math.log((len(self.body[i])+15)/(avg+15)))
                    delta = (.23 if name=="convomem" else -.10)*length
                scores[i] += peak*delta
            return
        if self.zh:
            core = ZH_QUERY_SHELL.sub(" ",q)
            terms = set(self.segments(core)+english(core))
            words = {}
            for w in terms:
                posting = self.post.get(w,()) if w.isascii() else self.span_postings(w)
                if posting:
                    words[w] = math.log((self.n+1)/(len(posting)+.5))
            mass = sum(words.values()) or 1
            width = max(10,len(core)*1.6)
            for i in pool:
                text = self.body[i]
                matched = {w for w in words if w in text}
                best = 0.0
                if len(matched)>1:
                    hits = sorted((m.start(),w) for w in matched for m in re.finditer(re.escape(w),text))
                    count = Counter()
                    value = 0.0
                    left = 0
                    for pos,w in hits:
                        if not count[w]:
                            value += words[w]
                        count[w] += 1
                        while hits[left][0] < pos-width:
                            old = hits[left][1]
                            count[old] -= 1
                            if not count[old]:
                                value -= words[old]
                            left += 1
                        best = max(best,value)
                delta = .45*best/mass
                if name == "MedicalRetrieval":
                    head = text[:min(90,max(18,len(text)//3))]
                    delta += .45*sum(words[w] for w in matched if w in head)/mass
                    delta -= .10*math.tanh(math.log((len(text)+15)/(avg+15)))
                scores[i] += delta*peak
            return
        core = EN_QUERY_SHELL.sub(" ",q)
        terms = list(dict.fromkeys(w for w in english(core) if w in self.idf and w not in FILLER))
        mass = sum(self.idf[w] for w in terms) or 1
        advice = bool(PAST_ADVICE.search(q) or SYNTHESIS.search(q))
        for i in pool:
            text = self.body[i]
            tokens = english(text)
            overlap = set(terms).intersection(tokens)
            cover = sum(self.idf[w] for w in overlap)/mass
            if name == "lme":
                role = "assistant" if advice else "user"
                delta = -.10*(cover+(self.role[i]==role))
            else:
                pairs = set(zip(tokens,tokens[1:]))
                phrase = sum(min(self.idf[a],self.idf[b]) for a,b in zip(terms,terms[1:]) if (a,b) in pairs)/mass
                delta = -.23*cover + .8*phrase - .23*bool(CLARIFY.search(text.partition("[image:")[0]))
            scores[i] += peak*delta

''')
replace_region("        if self.fingerprint:\n            best = heapq.nlargest(min(k, self.n)", "        return [self.ids[i] for i in best]",'''        if not scores:
            return []
        tie = (lambda i:(scores[i],self.fingerprint[i])) if self.fingerprint else scores.__getitem__
        if self.name in {"scidocs","convomem","arguana","MedicalRetrieval","MMarcoRetrieval","membench","lme"}:
            pool = heapq.nlargest(min(max(85,k),self.n),range(self.n),key=tie)
            self.rerank(normalize(question),pool,scores)
            best = heapq.nlargest(min(k,len(pool)),pool,key=tie)
        else:
            best = heapq.nlargest(min(k,self.n),range(self.n),key=tie)
''')

(root/"deep_c.py").write_text(s,encoding="utf8")
