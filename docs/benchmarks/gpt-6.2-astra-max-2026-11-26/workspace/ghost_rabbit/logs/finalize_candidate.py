from pathlib import Path

root=Path(__file__).resolve().parents[1]
src=(root/"agents/submissions/deltahybridterminal.cpp").read_text(encoding="utf-8")
src=src.replace(
    "        array<int,98> vulnerable{};",
    """        // Old, already permanent refuges do not make an unrelated
        // placement worse. Compare only the stars threatened after p.
        array<int, 7 * 7 * 2> vulnerable{};""")
src=src.replace("    double centerDistance=0,novelty=0;\n    bool localHunt=false;",
    """    // A compact, repeatedly visited region benefits from a longer
    // construction phase and enough reserve to react after placing a trap.
    double centerDistance = 0, novelty = 0;
    bool localHunt = false;""")
src=src.replace("                radial+=h.weight*distance(h.p,cellId(1,0,0));\n                unfamiliar+=h.weight*(turn-board[h.p].lastSeen>20);",
    """                if (turn <= 150) {
                    radial += h.weight * distance(h.p,cellId(1,0,0));
                    unfamiliar += h.weight * (turn - board[h.p].lastSeen > 20);
                }""")
src=src.replace("            centerDistance=.976*centerDistance+.024*radial;\n            novelty=.976*novelty+.024*unfamiliar;\n            if(turn==150)localHunt=centerDistance+2*novelty<9.0;",
    """            if (turn <= 150) {
                centerDistance = .976*centerDistance + .024*radial;
                novelty = .976*novelty + .024*unfamiliar;
                if (turn == 150) localHunt = centerDistance + 2*novelty < 9.0;
            }""")
src=src.replace("            if(turn==5000){forced.reset();action=lastShot();}\n            else if(!forced && !seekPocket(action)) {",
    """            if (turn == 5000) {
                forced.reset();
                action = lastShot();
            } else if(!forced && !seekPocket(action)) {""")
(root/"agents/submissions/followup_finalist.cpp").write_text(src,encoding="utf-8")
