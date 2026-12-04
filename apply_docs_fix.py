#!/usr/bin/env python3
"""Apply the 4 Dec 2026 documentation fixes, then rebuild and check the spec mirror.
Run from the repository root:  python apply_docs_fix.py
"""
import subprocess
import sys


def sub(path, old, new):
    with open(path, encoding="utf-8", newline="") as f:
        t = f.read()
    if t.count(old) != 1:
        sys.exit("STOP: expected one match in %s for: %s (found %d)" % (path, old[:70], t.count(old)))
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write(t.replace(old, new))


# ---- spec 13 ----
P = "spec/013-distribution-et-modele-economique-zero-budget.md"
sub(P, "- Aucun skin exclusif payant, pack cosmétique payant qui retire une partie du catalogue aux autres joueurs, exclusivité officielle par plateforme/région ou contenu de gameplay payant.",
    "- Aucun contenu payant d'aucune sorte (décision du propriétaire du 2 décembre 2026) : ni skin ou cosmétique payant, ni DLC ou pack payant, ni caisse à butin, ni monnaie premium, ni avantage de gameplay payant. Aucune exclusivité officielle par plateforme ou par région. Tout le contenu et toutes les mises à jour sont gratuits pour tous les joueurs.")
sub(P, "Ne pas payer tant que le budget n'existe pas. Le jeu restera gratuit",
    "Ne pas payer tant que le budget n'existe pas ; ce frais peut être financé par les dons facultatifs décrits plus bas. Le jeu restera gratuit")
sub(P, "### Financement facultatif sans rendre le jeu payant\n"
    "- Dons volontaires et soutien communautaire, sans contrepartie qui affecte le gameplay ou l'accès au catalogue cosmétique officiel.\n"
    "- Soutien participatif / financement communautaire, uniquement avec une présentation transparente de l'objectif, du budget et des risques.\n"
    "- Éventuellement partenariats ou mécénat, sans céder le contrôle du gameplay ni les données des joueurs.\n",
    "### Dons facultatifs, uniquement pour la mise en ligne sur Steam\n"
    "- Le propriétaire peut accepter des dons volontaires et facultatifs. Leur seul but est de financer les frais de mise en ligne sur Steam (Steam Direct Fee) ; aucun autre usage n'est prévu (précision du propriétaire du 4 décembre 2026).\n"
    "- Un don n'apporte aucune contrepartie : ni contenu, ni cosmétique, ni avantage de gameplay, ni accès privilégié au catalogue, ni avantage de matchmaking.\n")
sub(P, "- Ne pas dépendre des dons pour payer des serveurs permanents : privilégier l'hébergement par les joueurs et des services gratuits dans leurs limites.\n",
    "- Les dons ne sont jamais des revenus garantis : le développement n'en dépend pas, et il ne faut pas compter sur eux pour payer des serveurs permanents (privilégier l'hébergement par les joueurs et des services gratuits dans leurs limites).\n"
    "- Aucun financement participatif ni partenariat n'est prévu. Toute autre forme de financement exige une décision explicite du propriétaire.\n")
sub(P, "- Toute offre ou tout lot cosmétique officiel doit rester soumis à la parité de catalogue et de déblocage : aucun skin officiel ne peut être rendu exclusivement payant, ni retiré du catalogue commun",
    "- Aucun cosmétique n'est vendu : les cosmétiques officiels se débloquent en jouant gratuitement (progression), avec les mêmes règles et le même catalogue pour tous. Aucun skin officiel ne peut être retiré du catalogue commun")
sub(P, "- Les dons volontaires et le soutien communautaire restent facultatifs, sans contrepartie de gameplay ni accès privilégié au catalogue. Ce ne sont jamais des revenus garantis et le développement ne doit pas dépendre de recettes hypothétiques.\n", "")
sub(P, "Avant toute sortie commerciale ou collecte de dons,", "Avant toute collecte de dons,")

# ---- decisions record ----
D = "DECISIONS_SETTINGS_LICENSE_2026-11-28.md"
anchor = "must be aligned later with `python Tools/split_spec.py join` and `python Tools/split_spec.py check`."
sub(D, anchor, anchor + "\n\n**Clarification, 4 Dec 2026 (owner):** optional donations are allowed for one purpose only, to pay the Steam listing fee; they give nothing in return (no content, cosmetic, advantage or priority). Spec section 13 was aligned with this section and this clarification on 4 Dec 2026.")

# ---- SUIVI ----
S = "SUIVI_PHASES_RIXE.md"
sub(S, "**Dernière mise à jour :** 1er décembre 2026", "**Dernière mise à jour :** 4 décembre 2026")
sub(S, "Still missing: invitations, P2P/relay, voice on EOS, and tests on separate machines and networks (the code path has been tested on one PC only). |",
    "Update 3 Dec 2026: EOS P2P direct and forced relay, rejoin after a match restart and reconnect of the same player (sections 65–68, 76), optional Epic account, friends and presence (section 70), invitations (section 71), private group (section 72) and clear connection error messages (section 73) are implemented and tested, all on one PC plus a VM on the same host. Still missing: voice on EOS, a real second PC on another network, and a real Epic friend (the friends list, `/rejoindre` and `/inviter NAME` were not run with one). |")
sub(S, "Aucun rapport de validation du matchmaking public ou de l'ensemble du contenu de lancement |",
    "Aucun rapport de validation du matchmaking public ou de l'ensemble du contenu de lancement. Seul un prototype interne du lobby public `/jouer` (EOS P2P uniquement) est testé à 2 joueurs, PC + VM (section 74) : ce n'est pas un matchmaking public ouvert. |")
sub(S, "Slide (section 55) and obstacle mantle (section 56) are implemented in C++ and tested in PIE with emulated lag only. |",
    "Slide (section 55) and obstacle mantle (section 56) are implemented in C++ and tested in PIE with emulated lag only. Update 3 Dec 2026: packaged late-join and reconnect (sections 59, 61), emulated bad network and a host in a separate VM (sections 62–63), performance at 2, 10 and 20 pawns (section 64), a standard 100-point / 10-minute match (section 75), seamless match restart (section 76) and host-validated player names (section 77), all on one physical PC; there is still no two-PC or Internet test. |")
sub(S, "**Prochaine action projet (mise à jour du 29 novembre 2026) :**",
    "**Prochaine action projet (liste du 29 novembre 2026, annotée le 4 décembre 2026 : l'item 3 reste à faire, l'item 4 est en grande partie traité par les sections 43, 59, 63, 68 et 76 ; la suite à jour est dans le « Next verifiable action » des sections 75 à 77) :**")

# ---- rebuild the generated mirror and check ----
subprocess.check_call([sys.executable, "Tools/split_spec.py", "join"])
subprocess.check_call([sys.executable, "Tools/split_spec.py", "check"])
print("OK: fixes applied. Now: git add -A, git commit, git push.")
