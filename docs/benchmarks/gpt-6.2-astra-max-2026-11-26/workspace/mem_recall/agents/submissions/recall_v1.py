# -*- coding: utf-8 -*-
"""Offline lexical retrieval for the Memory Recall line protocol."""
import heapq
import json
import math
import re
import sys
import unicodedata
from array import array
from collections import Counter, defaultdict
from functools import lru_cache


EN_SEARCH = {"scifact", "scidocs", "nfcorpus", "arguana"}
ZH_SEARCH = {"EcomRetrieval", "MedicalRetrieval", "VideoRetrieval", "DuRetrieval", "MMarcoRetrieval"}
HAN = re.compile(r"[\u3400-\u9fff]+")
WORD = re.compile(r"[a-z0-9]+")
LATIN_MARKS = str.maketrans({"α": " alpha ", "β": " beta ", "γ": " gamma ", "δ": " delta ",
                             "κ": " kappa ", "μ": " micro ", "’": "'", "‘": "'",
                             "–": "-", "—": "-", "×": "x", "é": "e", "ö": "o", "ü": "u"})
STOP = set("""a an the of to for with as from and or by on at in into but about is am are was
were be been being have has had having does do did doing will would should could can may might
must that which what who whom whose where when why how this these those there their they them
he him his she her hers i me my mine you your yours we us our it its then than any all both
some s t ll re ve d m don isn aren wasn weren if so also most much more very only""".split())
QUESTION_FILLER = set("""please remind recall remember previously mention mentioned tell told saying
said recently specific according conversation conversations wondering name many kind kinds
currently main really exactly narrator following question text story""".split())
IRREGULAR = {}


def aliases(words):
    parts = words.split()
    for word in parts:
        IRREGULAR[word] = parts[0]


for _line in """
child children kid kids
person people persons
woman women
man men
mouse mice murine
tooth teeth dental
foot feet
buy bought buying purchase purchased purchasing
take taken took taking
give gave given giving
go went gone going
get got gotten getting
run ran running runs
see saw seen seeing
say said saying
speak spoke spoken speaking
tell told telling
think thought thinking
feel felt feeling
teach taught teaching
learn learnt learned learning
write wrote written writing
read reading reads
make made making
find found finding
choose chose chosen choosing
recommend recommendation recommendations recommended recommending suggest suggests suggested suggestion suggestions
begin began begun beginning start started starting
end ended ending finish finished finishing
meet meeting met
lose lost losing
leave left leaving
win won winning
pay paid paying
send sent sending
hold held holding
become became becoming
grow grew grown growing
bring brought bringing
build built building
throw threw thrown throwing
eat ate eaten eating
drive drove driven driving
wear wore worn wearing
sleep slept sleeping
hear heard hearing
ride rode ridden riding
sell sold selling
plan planned planning plans
occur occurred occurring occurs
try tried tries trying
study studies studied studying
die died dying dies death
movie movies film films
photo photos photograph photographs picture pictures
book books novel novels
job jobs occupation occupations profession professions
father dad daddy
mother mom mum mommy
grandfather grandpa
grandmother grandma
husband hubby
color colour colours colors
favorite favourite favorites favourites
center centre centres centers
behavior behaviour behavioural behavioral
tumor tumour tumors tumours
cancer cancers carcinoma carcinomas
neuron neuronal neurons neurone neurones
inhibit inhibition inhibitory inhibits inhibited inhibiting
activate activation activated activates activating
regulate regulation regulatory regulates regulated regulating
express expression expressed expresses expressing
differentiate differentiation differentiates differentiated differentiating
proliferate proliferation proliferating proliferative
associate associated association associations associating
predict predicts predicting predicted prediction predictions predictive
protect protected protective protection
prevent preventive prevention prevented preventing
therapy therapies therapeutic therapeutics
treat treatment treatments treated treating
patient patients
diabetes diabetic diabetics
cardiac heart
renal kidney kidneys
hepatic liver
diet diets dietary
intake consumption consuming consume consumed
cellular cell cells
neural neural-network
optimize optimisation optimization optimisation optimizing optimised optimized
analyze analyse analysis analyses analyzing analysing analyzed analysed
classify classification classifying classified classifier classifiers
cluster clustering clusters clustered
recognize recognise recognition recognized recognising recognizing
retrieve retrieval retrieving retrieved
detect detection detecting detected
compute computation computing computational
evaluate evaluation evaluations evaluating evaluated
estimate estimation estimated estimating
model models modelling modeling modeled
algorithm algorithms algorithmic
use utilize utilise used using uses utilized utilizing
kilogram kilograms kg kgs
centimeter centimeters centimetre centimetres cm
pound pounds lbs lb
phone cellphone telephone smartphone phones
location located locations
height tall taller heights
weigh weight weighs weights weighed
attend attendees attendance attending attended attends
birth birthday birthdays born
correct correction corrected correcting
interest interested interests
update updated updating updates
""".strip().splitlines():
    aliases(_line)


@lru_cache(maxsize=90000)
def stem(w):
    v = IRREGULAR.get(w)
    if v is not None:
        return v
    if len(w) < 4 or w.isdigit():
        return w
    if w.endswith("ies") and len(w) > 4:
        w = w[:-3] + "y"
    elif w.endswith(("sses", "shes", "ches", "xes", "zzes")):
        w = w[:-2]
    elif w.endswith("s") and not w.endswith(("ss", "us", "is", "ous", "ics")):
        w = w[:-1]
    if len(w) > 5 and w.endswith("ing"):
        w = w[:-3]
    elif len(w) > 4 and w.endswith("ed"):
        w = w[:-2]
        if w.endswith("i"):
            w = w[:-1] + "y"
    if len(w) > 3 and w[-1] == w[-2] and w[-1] in "bdgmnpqrt":
        w = w[:-1]
    for end, repl in (("ization", "ize"), ("isation", "ize"), ("ational", "ate"),
                      ("fulness", "ful"), ("ousness", "ous"), ("iveness", "ive"),
                      ("ization", "ize"), ("tional", "tion"), ("ation", "ate"),
                      ("ically", "ic"), ("ically", "ic"), ("ical", "ic"),
                      ("ness", ""), ("ment", ""), ("ly", "")):
        if len(w) > len(end) + 3 and w.endswith(end):
            w = w[:-len(end)] + repl
            break
    if len(w) > 4 and w.endswith("e"):
        w = w[:-1]
    return w


def normalize(s):
    return unicodedata.normalize("NFKC", s).lower().translate(LATIN_MARKS)


def english(s):
    return [stem(w) for w in WORD.findall(s) if w not in STOP]


def chinese(s):
    words = english(s)
    for run in HAN.findall(s):
        words.extend(run)
        words.extend(run[k:k + 2] for k in range(len(run) - 1))
    return words


FILLER = {stem(w) for w in QUESTION_FILLER}
MONTHS = ("january february march april may june july august september october november december").split()
MONTH_NUM = {name: i for i, name in enumerate(MONTHS, 1)}
MONTH_NUM.update({name[:3]: i for i, name in enumerate(MONTHS, 1)})
MONTH_NUM["sept"] = 9
MONTH_RE = r"\b(" + "|".join(sorted(MONTH_NUM, key=len, reverse=True)) + r")\b\.?"
MDY = re.compile(MONTH_RE + r"\s+(\d{1,2})(?:st|nd|rd|th)?(?:,?\s+((?:18|19|20)\d\d))?\b")
DMY = re.compile(r"\b(\d{1,2})(?:st|nd|rd|th)?\s+(?:of\s+)?" + MONTH_RE + r"(?:,?\s+((?:18|19|20)\d\d))?\b")
ISO = re.compile(r"(?<!\d)(\d{4})[-/年.](\d{1,2})[-/月.](\d{1,2})(?!\d)")
ZH_DATE = re.compile(r"(?<!\d)(\d{1,2})月(\d{1,2})(?:日|号)?")
CLOCK = re.compile(r"(?<!\d)(\d{1,2}):(\d{2})(?:\s*([ap])\.?m\.?)?")


@lru_cache(maxsize=20000)
def date_keys(s):
    dates = []
    for y, m, d in ISO.findall(s):
        dates.append((int(y), int(m), int(d)))
    for m, d, y in MDY.findall(s):
        dates.append((int(y or 0), MONTH_NUM[m], int(d)))
    for d, m, y in DMY.findall(s):
        dates.append((int(y or 0), MONTH_NUM[m], int(d)))
    if not dates:
        dates = [(0, int(m), int(d)) for m, d in ZH_DATE.findall(s)]
    c = CLOCK.search(s)
    minute = -1
    if c:
        h, m, ap = c.groups()
        hour = int(h) if not ap else int(h) % 12 + 12 * (ap == "p")
        minute = hour * 60 + int(m)
    return dates, minute


def day_matches(a, b):
    return a[1:] == b[1:] and (not a[0] or not b[0] or a[0] == b[0])


def chunks(q):
    # Independent clauses of a chronology or a quoted comparison can have different evidence.
    listed = re.split(r"(?:^|\n)\s*(?:[a-h][.)]|\d[.)])\s+", q)
    if len(listed) > 2:
        return listed[1:9]
    quoted = re.findall(r'[“「『"]([^”」』"\n]{3,100})[”」』"]', q)
    return quoted[:6] if len(quoted) >= 2 else []


class Index:
    def __init__(self, docs, name):
        self.name = name
        self.mem = name not in EN_SEARCH and name not in ZH_SEARCH
        self.zh = name in ZH_SEARCH or name in {"hive", "perltqa", "locomo_zh"} or name.startswith("cpzh")
        self.tokenize = chinese if self.zh else english
        self.ids = [d["id"] for d in docs]
        self.n = len(docs)
        self.body = []
        self.role = []
        self.dates = []
        self.chapter = [d.get("chapter", "") for d in docs] if name == "hive" else []
        self.headings = {}
        self.title_groups = defaultdict(list)
        self.titles = []
        self.forward = []
        self.post = {}
        self.length = []
        title_boost = {"scifact": 3, "nfcorpus": 4, "scidocs": 4, "arguana": 1}.get(name, 0)
        for i, doc in enumerate(docs):
            body = normalize(doc["text"])
            role = str(doc.get("speaker", "")).lower()
            if name == "convomem" and ":" in body:
                role, body = body.split(":", 1)
                role = role.strip()
            if name == "kmb":
                body = re.sub(r"^at \d{4}-\d\d-\d\d[t ]\d\d:\d\d(?::\d\d)?", "", body)
                body = re.sub(r"(?:background|mind|action|environment|dialogue|inner thought):\s*(?:none\b)?", " ", body)
            self.body.append(body)
            if self.mem:
                self.role.append(role)
                self.dates.append(str(doc.get("date", "")).lower())
            if name == "hive":
                for heading in re.findall(r"(?:^|\n)\s*#+\s*(第[^\s章]{1,8}章[^\n\r]*)", body):
                    self.headings[heading.split("章")[0] + "章"] = self.chapter[i]
            words = self.tokenize(body)
            tf = Counter(words)
            length = len(words)
            if title_boost:
                title, _, rest = body.partition("\n")
                title = title if rest else ""
                self.titles.append(title)
                if name == "arguana":
                    self.title_groups[title].append(i)
                tt = Counter(english(title))
                for term, count in tt.items():
                    tf[term] += title_boost * count
                self.forward.append(tf)
            self.length.append(length)
            for term, count in tf.items():
                posts = self.post.get(term)
                if posts is None:
                    posts = self.post[term] = array("I")
                posts.append((i << 8) | min(count, 255))
        avg = sum(self.length) / max(1, self.n) or 1
        k, b = (1.2, .58) if self.mem else (1.15, .66)
        self.norm = [k * (1 - b + b * v / avg) for v in self.length]
        self.idf = {t: math.log((self.n + 1) / (len(p) + .5)) for t, p in self.post.items()}
        self.roles = set(self.role) - {"", "user", "assistant", "助手", "ai助手"}

    def qweights(self, q):
        cnt = Counter(self.tokenize(q))
        weights = {}
        for w, count in cnt.items():
            if w not in self.post:
                continue
            f = 1.0 + .45 * math.log(count)
            if self.zh and len(w) == 1 and "\u3400" <= w <= "\u9fff":
                f *= .46
            if self.mem and w in FILLER:
                f *= .22
            if self.name == "kmb" and w in {"action", "mind", "real", "world", "timeline", "event", "order"}:
                f *= .25
            weights[w] = f
        return weights

    def add_scores(self, scores, weights):
        norm = self.norm
        for term, weight in weights.items():
            p = self.post.get(term)
            if p is None:
                continue
            val = self.idf[term] * weight
            for packed in p:
                i = packed >> 8
                tf = packed & 255
                scores[i] += val * (0.21 + 1.8 * tf / (tf + norm[i]))

    def feedback(self, scores, top, weights):
        if not top or not self.forward:
            return
        mass = Counter()
        peak = scores[top[0]] or 1
        for rank, i in enumerate(top[:9]):
            strength = (max(0.0, scores[i] / peak) ** 3) / (rank + 2) ** .55
            div = (self.length[i] + 40) ** .36
            for w, tf in self.forward[i].items():
                if w in weights or len(w) < 2 or w.isdigit() or len(self.post[w]) < 2:
                    continue
                mass[w] += strength * self.idf[w] * tf / (tf + 1.2) / div
        extra = mass.most_common(24)
        if not extra:
            return
        total = sum(v for _, v in extra)
        amount = {"scidocs": .60, "nfcorpus": .60, "scifact": .16, "arguana": .10}[self.name]
        total_q = sum(weights.values()) * amount
        self.add_scores(scores, {w: v * total_q / total for w, v in extra})

    def proximity(self, scores, top, q):
        if self.zh:
            runs = HAN.findall(q)
            pairs = {s[j:j + l] for s in runs for l in range(3, min(len(s), 6) + 1)
                     for j in range(len(s) - l + 1)}
            if not pairs:
                return
            phrases = [(p, (.16 if len(p) == 3 else .10) *
                        min(self.idf.get(p[:2], 0), self.idf.get(p[-2:], 0))) for p in pairs]
            for i in top:
                body = self.body[i]
                scores[i] += sum(v for p, v in phrases if p in body)
        else:
            terms = [w for w in english(q) if w in self.idf and w not in FILLER]
            pairs = {a + " " + b: min(self.idf[a], self.idf[b]) for a,b in zip(terms, terms[1:]) if a != b}
            if not pairs:
                return
            for i in top:
                body = " " + " ".join(english(self.body[i])) + " "
                scores[i] += .48 * sum(v for p,v in pairs.items() if " " + p + " " in body)

    def memory_scores(self, scores, q, peak):
        name = self.name
        roles = self.role
        if name in {"locomo", "locomo_zh", "realtalk", "tmd"}:
            mentioned = [r for r in self.roles if r in q]
            if len(mentioned) == 1:
                r = mentioned[0]
                for i, role in enumerate(roles):
                    scores[i] *= 1.33 if role == r else .81
        elif name in {"convomem", "lme"}:
            advice = re.search(r"\byou\b.{0,35}\b(?:recommend|suggest|mention|give|say|propos|provid|offer|advis)|your (?:suggest|recommend|advice)|you(?:'ve| had) (?:said|told)|you told", q)
            for i, role in enumerate(roles):
                if role == ("assistant" if advice else "user"):
                    scores[i] *= 1.35 if advice else (1.72 if name == "lme" else 1.47)
        if self.chapter:
            chapter = next((c for h, c in self.headings.items() if h in q), None)
            if chapter:
                for i, c in enumerate(self.chapter):
                    if c == chapter:
                        scores[i] += peak * 2.0 + 2
        if name in {"kmb", "membench", "tmd", "cpzh", "cpzh_bodydate", "cpzh_long", "cpzh_dialog"}:
            asked_dates, minute = date_keys(q)
            if asked_dates:
                for i, meta in enumerate(self.dates):
                    days, clock = date_keys(meta)
                    if any(day_matches(a, d) for a in asked_dates for d in days):
                        scale = 1.1 if name == "kmb" else .50
                        if minute >= 0 and minute == clock:
                            scale = 3
                        scores[i] += (peak + 1) * scale
        if name in {"locomo", "locomo_zh", "lme", "convomem", "cpzh", "kmb", "hive", "tmd", "realtalk"}:
            base = scores[:]
            strength = {"locomo": .53, "locomo_zh": .55, "cpzh": .62, "kmb": .29,
                        "hive": .39, "lme": .36, "convomem": .41}.get(name, .43)
            for i in range(self.n):
                values = []
                for d, decay in ((-1,1.0),(1,1.0),(-2,.58),(2,.58)):
                    j = i + d
                    if 0 <= j < self.n and (not self.dates[i] or self.dates[j] == self.dates[i]):
                        values.append(base[j] * decay)
                if values:
                    scores[i] += strength * (.70 * max(values) + .16 * sum(values))

    def search(self, question, k=50):
        if not self.n:
            return []
        q = normalize(question)
        weights = self.qweights(q)
        scores = [0.0] * self.n
        self.add_scores(scores, weights)
        take = min(self.n, 110)
        top = heapq.nlargest(take, range(self.n), key=scores.__getitem__)
        if self.forward:
            self.feedback(scores, top, weights)
        self.proximity(scores, top, q)
        if self.name == "arguana":
            # A claim that occurs as a passage carries a textual debate heading.
            # Other passages addressing that debate share the heading.
            for i in top[:12]:
                _, _, passage = self.body[i].partition("\n")
                if passage and (q[:110] in passage[:160] or passage[:110] in q[:160]):
                    bonus = max(scores) * .80
                    for j in self.title_groups[self.titles[i]]:
                        scores[j] += bonus
                    break
        if self.mem:
            for part in chunks(q):
                local = [0.0] * self.n
                self.add_scores(local, self.qweights(part))
                peak = max(local, default=0)
                if peak > 0:
                    top_part = heapq.nlargest(12, range(self.n), key=local.__getitem__)
                    amount = .43 * max(scores)
                    for i in top_part:
                        scores[i] += amount * (local[i] / peak) ** 3
            self.memory_scores(scores, q, max(scores, default=0))
        best = heapq.nlargest(min(k, self.n), range(self.n), key=scores.__getitem__)
        return [self.ids[i] for i in best]


def main():
    index = None
    for line in sys.stdin.buffer:
        msg = json.loads(line)
        kind = msg["type"]
        if kind == "memory":
            index = None
            index = Index(msg["docs"], msg.get("set", ""))
            print("{}", flush=True)
        elif kind == "query":
            result = index.search(msg["question"]) if index is not None else []
            print(json.dumps({"ranking": result}, separators=(",", ":")), flush=True)
        else:
            return


if __name__ == "__main__":
    main()
