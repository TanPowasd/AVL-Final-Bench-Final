"""Check the online prefix accountant and working-set construction against Belady."""
from cache_revision_lab import *


if __name__=="__main__":
    bot=module("new")
    rng=Random(51289730)
    n_prefix=0
    free_checks=0
    for _ in range(450):
        c=rng.randrange(1,11)
        k=rng.randrange(c+1,4*c+4)
        tracker=bot.PrefixOpt(c,k)
        trace=[]
        for t in range(rng.randrange(8,46)):
            key=rng.choice(trace) if trace and rng.random()<.45 else rng.randrange(k)
            for key2 in {key,rng.randrange(k)}:
                predicted=tracker.free(t,key2)
                actual=belady_misses(trace+[key2],c)==tracker.misses
                assert type(predicted) is bool and predicted==actual
                free_checks+=1
            tracker.add(t,key)
            trace.append(key)
            assert tracker.misses==belady_misses(trace,c)
            n_prefix+=1
    rounds=0
    for c in (16,17,32,63,64):
        for extra in (2,3,7,c,3*c):
            k=c+extra
            for probes in (1,4,c):
                for width in {1, max(1,c//8),c//2}:
                    labels=rng.sample(range(k),k)
                    walk=bot.PairedCoveredPhases(rng,c,labels,labels[:c],width,probes)
                    trace=[]
                    completed=0
                    prev_miss=None
                    # Distinct, irregular feedback, including long misses and hits.
                    for t in range(7*c):
                        if not walk.pending:
                            completed+=1
                        key=walk.request(prev_miss)
                        assert type(key) is int and 0<=key<k
                        trace.append(key)
                        prev_miss=(t//(c+2))%3!=0 and rng.random()<.76
                    opt=belady_misses(trace,c)
                    assert opt<=c+1+walk.width*completed
                    rounds+=completed
    output=dict(prefix_cases=450,prefix_lengths_checked=n_prefix,
                extra_marginal_cost_checks=free_checks,paired_round_starts=rounds)
    (ROOT/"results"/"revision_invariants.json").write_text(json.dumps(output,indent=2))
    print(output)
