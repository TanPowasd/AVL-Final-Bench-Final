"""Exercise the runner's timeout and anonymous-id protocol on synthetic banks."""
import json
import pathlib
import random
import sys

root=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/"engine"))
import runner


def collision():
    lead=("We need to compare the available evidence carefully before making a decision about public resources. "
          "The proposal has a long history and it is important to account for the benefits as well as the possible costs. "
          "Several independent reviews have considered its long term effects in detail. ")
    a=lead+"  Ceramic recycling would save kiln fuel by reusing broken porcelain."
    b=lead+"  Lending e-books improves local library accessibility on digital devices."
    docs=[("a","Materials\n"+a),("right","Materials\nRecycled ceramic fragments contaminate kilns and ruin the porcelain glaze."),
          ("b","Libraries\n"+b),("different","Libraries\nLending digital library books requires subscriptions and electronic devices.")]
    return [{"id":i,"text":v} for i,v in docs],a,"right"


def large():
    rng=random.Random(845882)
    vocab=["term"+str(i) for i in range(1800)]
    docs=[]
    for i in range(4200):
        lead="Consider "+ " ".join(rng.sample(vocab,7))
        body="Local authorities should review this claim " + " ".join(rng.sample(vocab,36))
        docs.append({"id":"r"+str(i),"text":"Public resources\n"+lead+".  "+body})
    query="More observatories would allow the public to see double stars.  Sharing astronomical instruments broadens educational access."
    docs.extend([{"id":"exact","text":"Public resources\n"+query},
                 {"id":"answer","text":"Observatories cannot always observe double stars because atmospheric turbulence affects astronomical instruments."}])
    docs[-1]["text"]="Public resources\n"+docs[-1]["text"]
    rng.shuffle(docs)
    return docs,query,"answer"


def measure(path):
    out={}
    for label,func in (("shared_prefix",collision),("crowded_heading",large)):
        docs,q,target=func()
        bot=runner.Bot(str(path))
        try:
            chars=sum(len(d["text"]) for d in docs)
            ok,_,build=bot.ask({"type":"memory","set":"arguana","bank_id":"opaque","docs":docs},runner.mem_limit(chars))
            if ok:
                ok,reply,elapsed=bot.ask({"type":"query","bank_id":"opaque","qid":"z","question":q},runner.STEP_LIMIT)
            else:
                reply,elapsed={},0
            rank=(reply or {}).get("ranking",[])
            out[label]={"n":len(docs),"build":round(build,3),"seconds":round(elapsed,3),"completed":ok,
                        "rank":rank.index(target)+1 if target in rank else None}
        finally:
            bot.close()
    return out


if __name__=="__main__":
    results={}
    for arg in sys.argv[1:]:
        path=(root/arg).resolve()
        results[path.name]=measure(path)
        print(path.name,results[path.name],flush=True)
    (root/"logs"/"deep_stress_result.json").write_text(json.dumps(results,indent=2),encoding="utf8")
