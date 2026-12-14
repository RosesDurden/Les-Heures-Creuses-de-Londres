# Choix et conséquences

*Spécification narrative · À ne pas afficher au joueur*

La partie suit le prologue puis six chapitres. Neuf décisions persistent. Les répliques de couleur, les quatre histoires secondaires et les gestes d’épilogue changent ce qui se voit, sans modifier la clé de fin. Tous les choix majeurs restent disponibles quelle que soit la branche précédente.

## Registre en ordre de jeu

| Clé | Lieu | Valeurs sauvegardées | Retour perceptible |
|---|---|---|---|
| A | 1.1 · minibus | `collectif` ou `trajet` | Soraya et Nell en personne, ou reconstitution plus fouillée avec Kit et récit écrit de Nell. |
| B | 2.4 · foyer | `kit` ou `course` | Confiance de Kit et annotation ou message de June et promesse du dépôt. |
| C | 3.2 · bureau | `joint` ou `calcul` | Aveu précoce ou confrontation publique. Les anciens salariés sont joints plus ou moins tôt. |
| D | 3.5 · cuisine | `parler` ou `report` | Alice entend la vérité entière ou uniquement le baiser. Deux formes de séparation. |
| S | 4.3 · entrepôt | `rendre` ou `garder` | Réparation volontaire ou réclamation du club. La confiance entre Sofia et Gabriel en dépend. |
| E | 4.5 · maison | `frere` ou `hotel` | Julien entre ou repart. L’accès aux soins reste indépendant. |
| F | 5.1 · centre | `entrer` ou `sortir` | Début d’un accompagnement ou carte conservée pour reprendre contact. |
| G | 5.3 · déjeuner | `refus`, `poste` ou `argent` | Décliner les deux offres, accepter la direction ou mener le chantage à son terme. |
| H | 6.5 · cinéma | `tribune`, `loge` ou `retrait` | Parole publique, pièces confiées au collectif en privé, ou retrait personnel. L’affaire de la mort avance dans les trois cas. |

## Règles de résolution

Appliquer la première règle satisfaite. Aucune addition de points, aucun sondage sur les intentions du joueur. Les conditions portent sur des actes déjà accomplis.

1. **Solitude.** Gabriel a continué sa course après la chute de Kit, repoussé la conversation avec Alice, gardé l’argent des sièges et laissé Julien partir. Les quatre ruptures réunies priment sur la réussite professionnelle ou le témoignage.
2. **Illusion.** Un marché accepté est tenu par le retrait. Autre possibilité, Gabriel garde la direction après une déposition privée mais a évité de parler à Alice ou de réparer le vol. La réussite matérielle lui permet d’entretenir sa façade.
3. **Boucle.** Après les deux tests précédents, il s’est retiré et a reporté la conversation avec Alice ou quitté le centre. La routine reprend. Une démarche de soin engagée n’est jamais effacée.
4. **Renaissance.** Il a transmis son échange dès le départ, parlé franchement à Alice, engagé la restitution, accepté de l’aide et gardé au moins un lien de confiance avec l’équipe, Kit ou Julien. Il a témoigné publiquement ou en privé. S’il est allé au bout du chantage, seule une déclaration publique de ce versement ouvre cette variante. Cette dernière condition est une convention dramatique du scénario.
5. **Acceptation.** Tous les autres parcours. Une vie pleinement habitable, construite autrement. La relation avec Sofia peut reprendre ou se terminer. Être célibataire n’équivaut jamais à la Solitude.

## Fonction de référence

Les entrées sont les neuf valeurs du registre, validées par le système de sauvegarde. Conserver un état incomplet au chargement d’un chapitre et attendre la confirmation de H avant de résoudre.

```python
def fin(A, B, C, D, S, E, F, G, H):
    if (B, D, S, E) == ("course", "report", "garder", "hotel"):
        return "Solitude"
    marche_tenu = G != "refus" and H == "retrait"
    facade = G == "poste" and H == "loge" and (D == "report" or S == "garder")
    if marche_tenu or facade:
        return "Illusion"
    if H == "retrait" and (D == "report" or F == "sortir"):
        return "Boucle"
    accompagne = A == "collectif" or B == "kit" or E == "frere"
    parole = H == "tribune" or (H == "loge" and G != "argent")
    if (parole and accompagne and C == "joint" and D == "parler"
            and S == "rendre" and F == "entrer"):
        return "Renaissance"
    return "Acceptation"
```

## Huit parties de référence

| Fin | A | B | C | D | S | E | F | G | H |
|---|---|---|---|---|---|---|---|---|---|
| Renaissance | collectif | course | joint | parler | rendre | hotel | entrer | refus | loge |
| Renaissance | trajet | kit | joint | parler | rendre | frere | entrer | argent | tribune |
| Acceptation | trajet | kit | joint | parler | rendre | frere | entrer | argent | loge |
| Acceptation | collectif | kit | calcul | parler | rendre | frere | entrer | refus | tribune |
| Illusion | collectif | kit | joint | parler | rendre | frere | entrer | argent | retrait |
| Illusion | trajet | kit | calcul | report | garder | frere | entrer | poste | loge |
| Solitude | collectif | course | calcul | report | garder | hotel | entrer | argent | retrait |
| Boucle | trajet | course | calcul | report | rendre | hotel | entrer | refus | retrait |

## Vérification exhaustive

Sept alternatives binaires et deux décisions à trois issues donnent **1 152 parcours principaux**. Les décomptes viennent d’un parcours exhaustif des entrées de la fonction. Ils décrivent la structure des possibilités, sans prédire les choix des joueurs.

| Épilogue | Parcours | Particularité |
|---|---:|---|
| Renaissance | 35 | La sortie la plus exigeante, y compris après un marché dénoncé. |
| Acceptation | 629 | Deux variantes amoureuses, des liens et des situations professionnelles différents. |
| Illusion | 328 | Deux sources d’aisance, la direction ou l’argent. |
| Solitude | 72 | Possible même en ayant témoigné et demandé de l’aide. |
| Boucle | 88 | Plusieurs décisions positives restent visibles malgré le retour de la routine. |
| **Total** | **1 152** | Une seule scène longue par parcours. |

**Point d’attention pour les premiers essais.** L’Acceptation rassemble plus de la moitié des combinaisons. La Renaissance est volontairement précise. Tester en particulier si l’on perçoit assez tôt la portée du mail d’Eddie et de l’étiquette des fauteuils. Si ces conditions paraissent arbitraires, donner une possibilité de réparation avant le vendredi, puis recalculer la distribution.

## Sauvegarde et reprise

Inscrire chaque valeur après le dernier geste de sa scène, avant les conséquences visibles. En sélection de chapitre, copier l’état précédent et invalider les décisions ultérieures. Un choix de ton ne peut écraser un choix confirmé. Si le joueur quitte l’assemblée avant confirmation, il retrouve les trois portes. Les quatre drapeaux secondaires servent uniquement aux ajouts de mise en scène décrits dans [les histoires annexes](18-missions-secondaires.md).

Une protection de cohérence est indispensable dans les contenus. Gabriel ne peut ni garder la somme après divulgation ni cumuler le salaire de direction avec les 48 000 livres. Le casier des archives ne contient jamais l’identité de Nell dans une pièce montrée à la presse. Il n’existe pas de sixième fin déclenchée par la photo du lycée.
