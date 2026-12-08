from pathlib import Path

root=Path(__file__).resolve().parents[1]
agents=root/"agents"/"submissions"
s=(agents/"deep_time.py").read_text(encoding="utf8")
side=(root/"logs"/"deep_channels.py").read_text(encoding="utf8")
side=side[:side.index("def query_likelihood")]+side[side.index("def query_coverage"):]
a,b=side.index("        maxdocs ="),side.index("        vocab =")
side=side[:a]+'''        order = heapq.nsmallest(min(6500,bank.n),range(bank.n),key=bank.fingerprint.__getitem__)
'''+side[b:]
a,b=side.index("            if bank.zh:"),side.index("            if not right: continue")
side=side[:a]+'''            left,_,right=body.partition("\\n")
'''+side[b:]
s=s.replace("class CalendarEvidence:",side+"\nclass CalendarEvidence:",1)
s=s.replace("from datetime import date\n\n\n","").replace("from collections import Counter, defaultdict","from collections import Counter, defaultdict\nfrom datetime import date")
s=s.replace("        self.average_chars =",'''        self.translation = PassageTranslation(self) if name=="nfcorpus" and self.n>=100 else None
        self.average_chars =''',1)
s=s.replace("        self.event_adjust(scores,q)\n        return scores",'''        self.event_adjust(scores,q)
        if self.calendar:
            evidence = self.calendar.score(self,q,scores)
            if evidence is not None:
                amount = {"kmb":.35,"locomo":.65,"locomo_zh":1.1}[self.name]
                self.mix(scores,evidence,amount,max(scores) or 1)
        if self.translation:
            self.mix(scores,self.translation.score(self,q),.10,max(scores) or 1)
        if self.name in {"cpzh","cpzh_long","cpzh_bodydate"}:
            amount = {"cpzh":1.8,"cpzh_long":.50,"cpzh_bodydate":.25}[self.name]
            self.mix(scores,query_coverage(self,q),amount,max(scores) or 1)
        return scores''')
s=s.replace("self.arg_exact = {}","self.arg_exact = defaultdict(list)")
s=s.replace("self.arg_exact[rest] = i","self.arg_exact[rest].append(i)")
s=s.replace("        exact = self.arg_exact.get(q.strip())","        exact_ids = set(self.arg_exact.get(q.strip(),()))")
s=s.replace("        if exact is not None:\n            topics = {self.titles[exact]: 1}",'''        if exact_ids:
            topics = dict.fromkeys(sorted({self.titles[i] for i in exact_ids}),1)''')
s=s.replace("and i != exact]","and i not in exact_ids]")
s=s.replace("[(exact,vec)]", "[(None,vec)]").replace("0 if j==row_id else math.exp", "0 if j==row_id or (row_id is None and j in exact_ids) else math.exp")
s=s.replace("if exact == j:", "if j in exact_ids:").replace("if exact is not None else 0","if exact_ids else 0")
s=s.replace("        self.typical_length = {}",'''        self.role_pattern = None
        if self.roles and name in {"locomo","locomo_zh","realtalk","tmd"}:
            patterns = []
            for role in sorted(self.roles,key=lambda r:(-len(r),r)):
                escaped = re.escape(role)
                if re.search("[a-z0-9]",role):
                    escaped = r"(?<![a-z0-9])"+escaped+r"(?![a-z0-9])"
                patterns.append(escaped)
            self.role_pattern = re.compile("|".join(patterns))
        self.typical_length = {}''')
s=s.replace('''            if name.startswith("locomo"):
                for role in self.roles:
                    text = text.replace(role, " ")''','''            if name.startswith("locomo") and self.role_pattern:
                text = self.role_pattern.sub(" ",text)''')
s=s.replace('''        if self.name.startswith("locomo") or self.name == "realtalk":
            for role in self.roles:
                content = content.replace(role, " ")''','''        if self.role_pattern and (self.name.startswith("locomo") or self.name == "realtalk"):
            content = self.role_pattern.sub(" ",content)''')
s=s.replace('''            if self.name.startswith("locomo"):
                for role in self.roles:
                    focus = focus.replace(role," ")''','''            if self.name.startswith("locomo") and self.role_pattern:
                focus = self.role_pattern.sub(" ",focus)''')
s=s.replace("mentioned = [r for r in self.roles if r in q]","mentioned = list(dict.fromkeys(self.role_pattern.findall(q))) if self.role_pattern else []")
a,b=s.index("                factor = .43"),s.index("        def vector(i):",s.index("                factor = .43"))
s=s[:a]+'''                self.weight[word] = inv**.68
        limit = 36
'''+s[b:]
s=s.replace("            tf = bank.forward[i] if bank.forward else Counter(bank.tokenize(bank.body[i]))","            tf = Counter(bank.tokenize(bank.body[i]))")
s=s.replace("        groups = bank.chapter if bank.chapter else bank.dates","        groups = bank.dates")
s=s.replace('widths = (3,8) if bank.chapter else ((5,14) if bank.name=="kmb" else (3,7))','widths = (5,14) if bank.name=="kmb" else (3,7)')
s=s.replace('            for w,v in self.expansion(clue, weights).items():','            for w,v in self.expansion(clue, weights).items():')
compile(s,"deep_e.py","exec")
(agents/"deep_e.py").write_text(s,encoding="utf8")
