## 16. Jeu multiplateforme et parité de gameplay

### Priorités de plateformes — ordre de livraison
1. **PC Windows : plateforme principale et priorité absolue.** La première version jouable, les validations de gameplay, le réseau, les performances et les mises à jour sont d'abord conçus et testés sur PC Windows. Aucun chantier secondaire ne doit retarder cette cible.
2. **Steam Deck : objectif de compatibilité après achèvement et validation formelle de la version PC Windows (phase 8).** La première build Windows jouable est un prérequis technique, mais ne déclenche pas à elle seule le portage ou les adaptations Steam Deck. Le résultat attendu est de pouvoir installer/lancer RIXE et y jouer réellement sur un Steam Deck, d'abord avec le client Windows via Proton (jeu ajouté comme jeu non-Steam). Il ne s'agit pas d'un jeu différent ni d'un simple préréglage graphique, et cela n'exige pas une publication sur la boutique Steam. Voir la section 73 pour les critères propres à l'appareil.
3. **Navigateur : piste secondaire et expérimentale.** Pixel Streaming ou un client web distinct ne doit être étudié qu'après la validation de la version PC et de la compatibilité Steam Deck, sans détourner les ressources nécessaires aux deux priorités. Aucun service distant payant n'est autorisé sans accord explicite.
4. **Linux natif et autres systèmes PC : étude ultérieure.** Une build Linux native peut être évaluée après les validations PC Windows et Steam Deck via Proton ; elle n'est pas un préalable à ces livraisons.
5. **PlayStation 5 et PlayStation 4 : objectif à long terme, explicitement différé.** Ne commencer ni portage ni travail spécifique console pendant les premières phases PC. Réévaluer seulement après une version PC stable et une compatibilité Steam Deck validée, en fonction de la faisabilité technique, de l'accès aux programmes développeurs et SDK, du matériel de test, des exigences de certification, des licences et des coûts. Toute dépense nécessite l'accord explicite du propriétaire et ne doit jamais bloquer la version PC.

Cet ordre exprime les priorités de livraison : il ne promet pas qu'une plateforme est déjà prise en charge. La présence d'un système ou d'un RHI dans la configuration Unreal ne constitue pas une preuve de compilation, de lancement ou de compatibilité réelle.

### Objectif de parité
RIXE doit conserver les mêmes règles, armes, cartes, déplacements, capacités, objectifs, progression et conditions de victoire sur toutes les plateformes effectivement prises en charge. Une différence de rendu est acceptable ; une différence de gameplay ou un avantage compétitif lié à la plateforme ne l'est pas.

### Distinguer les voies techniques
1. **Client Unreal natif PC** : Windows est la cible de référence initiale. C'est la voie qui conserve directement le rendu Unreal local ; les niveaux de qualité peuvent varier selon le matériel. L'exécution Windows via Proton sur Steam Deck est traitée comme un objectif de compatibilité distinct, défini à la section 73.
2. **Navigateur avec Pixel Streaming** : exécuter une build Unreal sur une machine distante équipée d'un GPU, puis transmettre image et son au navigateur via WebRTC et renvoyer les commandes du joueur. Cette voie conserve réellement le rendu Unreal dans le navigateur, mais elle exige une infrastructure GPU, de la bande passante et une faible latence. Elle n'est pas considérée comme gratuite ou scalable par défaut et ne doit pas être déployée à grande échelle tant que le financement et les tests réseau ne le permettent pas.
3. **Client web natif allégé** : si le streaming Unreal est trop coûteux ou trop lent, développer un client navigateur distinct avec rendu WebGL/WebGPU et interface adaptée. Il doit utiliser les mêmes règles de jeu, données, armes, cartes fonctionnelles, timings, validations serveur et protocole réseau que les clients Unreal. Les différences visuelles doivent rester cosmétiques et ne jamais masquer des informations utiles ou modifier les hitboxes, collisions, visibilité compétitive ou sensations de contrôle.

Ne pas présenter un client WebGL/WebGPU comme un jeu rendu par Unreal Engine : ce serait un rendu distinct. Ne pas supposer qu'un export HTML5/WebAssembly Unreal est une cible officielle prête à l'emploi pour UE 5.8. Le Pixel Streaming est la piste documentée pour afficher une application Unreal dans un navigateur.

### Architecture exigée pour préserver l'équité
- Séparer autant que possible règles de gameplay et autorité serveur du rendu et de l'interface propres à chaque plateforme.
- Le serveur décide des dégâts, tirs, collisions pertinentes, déplacements autorisés, capacités, apparitions, score, événements de carte et résultats ; les clients ne font que présenter et prédire visuellement dans les limites validées.
- Définir une spécification commune et versionnée des règles, des armes, des cartes, des timings, des données de match et du protocole réseau.
- Prévoir cross-play et salons communs entre plateformes compatibles, avec contrôles de latence, input, aide à la visée et équilibre clavier/souris/manette/tactile. Ne jamais donner un avantage artificiel à une plateforme.
- Garder une base de contenu et de règles commune. Les niveaux de détail, textures, éclairage, effets, résolution et fréquence d'images peuvent être adaptés au matériel, sans modifier la simulation compétitive.
- Tester séparément latence, stabilité, fréquence d'images, précision des commandes, lisibilité, accessibilité et performances sur chaque plateforme réellement ciblée.
- Le navigateur doit rester utilisable sans installation lourde ; prévoir une page d'accueil légère, contrôles compatibles et avertissements clairs si l'appareil ou la connexion ne permet pas une expérience correcte.

### Déploiement progressif et contrainte zéro euro
- **Étape 1 :** stabiliser, empaqueter et valider le client Unreal Windows sur PC. C'est le premier livrable et la base de référence.
- **Étape 2 :** après validation formelle de la version PC Windows terminée (phase 7), valider la jouabilité sur un Steam Deck réel via Proton ; suivre les critères de la section 73. Une première build Windows jouable ne suffit pas à ouvrir cette étape.
- **Étape 3 :** après les jalons PC et Steam Deck, comparer objectivement Pixel Streaming et client web allégé sur latence, qualité, coût par joueur, compatibilité et charge de développement ; ne réaliser un prototype navigateur que si cela ne compromet pas les priorités précédentes.
- **Étape 4 :** étudier une build Linux native ou d'autres systèmes PC si les résultats, le support et les moyens le justifient.
- **Étape 5 :** étudier les portages PlayStation 5 et PlayStation 4 à long terme seulement, après validation PC/Steam Deck et revue des contraintes d'accès, certification, licences, matériel et coûts. Aucun portage console n'est engagé implicitement par ce cahier des charges.
- Aucun serveur GPU, hébergement cloud, abonnement, kit de développement ou service payant sans accord explicite : budget actuel 0 €.

Références techniques Epic à vérifier pour la version du moteur utilisée :
- Pixel Streaming UE 5.8 : https://dev.epicgames.com/documentation/unreal-engine/overview-of-pixel-streaming-in-unreal-engine
- Infrastructure Pixel Streaming : https://dev.epicgames.com/documentation/unreal-engine/pixel-streaming-infrastructure
- Plateformes et packaging UE 5.8 : https://dev.epicgames.com/documentation/en-us/unreal-engine/packaging-your-project
