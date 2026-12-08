from datetime import date


class CalendarEvidence:
    """Ground explicit query dates in event timestamps and relative utterances."""
    def __init__(self,bank,docs):
        self.rows=[]
        self.narrated=bank.name=="kmb"
        dates={}
        for i,raw in enumerate(docs):
            stamp=bank.dates[i]
            if stamp not in dates:
                items,_=date_keys(stamp)
                ref=self.as_date(items[0]) if items else None
                dates[stamp]=ref
            ref=dates[stamp]
            valid=[]
            minute=-1
            if self.narrated:
                m=re.match(r"at (\d{4}-\d{2}-\d{2})[t ](\d\d):(\d\d)",raw["text"][:45],re.I)
                if m:
                    minute=int(m[2])*60+int(m[3])
                    if ref is None:
                        try: ref=date.fromisoformat(m[1])
                        except ValueError: pass
            elif ref is not None:
                t=bank.body[i]
                mark=ref.toordinal()
                for pat,delta in ((r"yesterday|昨天",-1),(r"tomorrow|明天",1),
                                  (r"day before yesterday|前天",-2),(r"day after tomorrow|后天",2),
                                  (r"(?:a|one) week ago|一周前|一星期前",-7)):
                    if re.search(pat,t):
                        valid.append(mark+delta)
                for n in re.findall(r"\b(\d{1,2}) days? ago|(\d{1,2})天前",t):
                    valid.append(mark-int(n[0] or n[1]))
                weekdays="monday tuesday wednesday thursday friday saturday sunday".split()
                for d,word in enumerate(weekdays):
                    if "last "+word in t:
                        valid.append(mark-((ref.weekday()-d)%7 or 7))
                for parts in date_keys(t)[0][:5]:
                    day=self.as_date((parts[0] or ref.year,parts[1],parts[2]))
                    if day: valid.append(day.toordinal())
            self.rows.append((ref,minute,tuple(valid)))

    @staticmethod
    def as_date(parts):
        try:
            return date(*parts)
        except (ValueError,OverflowError):
            return None

    def score(self,bank,q,scores):
        full,clock=date_keys(q)
        cn_dates=re.findall(r"(?:(\d{4})年)?(\d{1,2})月(\d{1,2})[日号]",q)
        if cn_dates:
            full=[(int(y or 0),int(m),int(d)) for y,m,d in cn_dates]
        years={int(y) for y in re.findall(r"(?<!\d)((?:18|19|20)\d\d)(?!\d)",q)}
        months={int(m) for m in re.findall(r"(\d{1,2})月",q)}
        for w in re.findall(r"[a-z]+",q):
            if w in MONTH_NUM and (w!="may" or years or full or re.search(r"\b(?:in|of|during|last) may\b",q)):
                months.add(MONTH_NUM[w])
        if not (full or months or years):
            return None
        part=None
        if self.narrated:
            if re.search(r"\bmorning\b|at dawn",q): part=(4,12)
            elif re.search(r"\bafternoon\b",q): part=(12,18)
            elif re.search(r"\bevening\b|at dusk",q): part=(17,23)
            elif re.search(r"\bnight\b|midnight",q): part=(20,5)
        peak=max(scores) or 1
        out=[0.0]*bank.n
        for i,(ref,minute,relative) in enumerate(self.rows):
            if not ref:continue
            if full:
                match=0.0
                for y,m,d in full:
                    day=self.as_date((y or ref.year,m,d))
                    if not day:continue
                    ordinal=day.toordinal()
                    diff=abs(ordinal-ref.toordinal())
                    if self.narrated:
                        val=1.0 if diff==0 else .09/(1+diff)
                    else:
                        val=1.0 if diff==0 else .48/(1+.24*diff)
                        if ordinal in relative:
                            val=1.12
                    match=max(match,val)
            else:
                match=float((not years or ref.year in years) and (not months or ref.month in months))
            if minute>=0:
                if clock>=0:
                    match*=.32+.90/(1+abs(minute-clock)/70)
                elif part:
                    a,b=part
                    hour=minute//60
                    inside=a<=hour<b if a<b else hour>=a or hour<b
                    if inside: match*=1.23
            out[i]=match*(.20+.80*max(0,scores[i]/peak))
        return out


