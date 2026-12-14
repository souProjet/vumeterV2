# Impression 3D & Diffuseur paramétrique

Toutes les pièces mécaniques et optiques du projet sont disponibles dans [`cad/`](../cad/) :
- **STL prêts à imprimer** : [`cad/stl/`](../cad/stl/)
- **Sources FreeCAD éditables** : [`cad/freecad/`](../cad/freecad/)
- **Générateur Python paramétrique** : [`cad/scripts/generate_diffuser_sample.py`](../cad/scripts/generate_diffuser_sample.py)

---

## 1. Le diffuseur PLA blanc (zéro point LED visible)

Pour un ruban **60 LED/m** (pas inter-LED de `16,7 mm`, angle de cône `120°`), les cônes lumineux de deux LEDs voisines se chevauchent à partir d'environ **10 à 12 mm** de distance. En plaçant la face avant du diffuseur à **18 mm** des LEDs avec une paroi fine de **0,8 mm** en PLA blanc, on obtient un dégradé parfaitement homogène sans perdre la luminosité.

![Coupe technique du diffuseur](assets/schema_diffuseur_coupe.png)

![Rendu 3D du diffuseur rectangulaire](assets/rendu_rectangulaire_3d.png)

### Comparatif des 3 variantes STL incluses (`cad/stl/`)

| Fichier STL | Profil | Épaisseur face | Usage recommandé |
| :--- | :--- | :---: | :--- |
| **`diffuseur_rectangulaire_fin_08mm.stl`** ⭐ | Rectangulaire (U clipsé sur bois `40×10 mm`) | **0,8 mm** | **Recommandé** — luminosité maximale, zéro point LED visible |
| `diffuseur_rectangulaire_80mm.stl` | Rectangulaire | 1,2 mm | Plus rigide, lumière plus douce (un peu plus atténuée) |
| `diffuseur_echantillon_80mm.stl` | Convexe + baffle interne | 1,2 mm | Diffusion ultra-douce (forte atténuation lumineuse) |

### Réglages d'impression recommandés (Cura / PrusaSlicer)

Testé en **PLA blanc standard** (ex. Anycubic Kobra 2 Pro, buse `0,4 mm`) :

- **Orientation** : debout verticalement (extrusion le long de Z), avec un **Brim (bordure) de 6–8 mm** pour une parfaite adhérence.
- **Largeur de ligne** : `0,4 mm` → une paroi de `0,8 mm` donne exactement **2 périmètres pleins**, zéro ligne de remplissage interne (donc aucune ombre interne !).
- **Hauteur de couche** : `0,20 mm` (bon compromis vitesse / diffusion régulière).
- **Remplissage (Infill)** : `0 %` ou `100 %` (sans effet sur les parois de `0,8 mm` qui sont 100 % périmètres).
- **Couture en Z (Z Seam)** : placer sur une arête arrière (côté bois) pour que la face avant soit totalement lisse.
- **Finition** : aucun ponçage nécessaire (un léger ponçage au grain 600–800 rend la surface encore plus mate si tu le souhaites).

---

## 2. Adapter le diffuseur à tes propres dimensions (script Python)

Si ta planche ou ton profilé ne fait pas `40 × 10 mm`, édite les paramètres en haut de [`cad/scripts/generate_diffuser_sample.py`](../cad/scripts/generate_diffuser_sample.py) puis relance :

```bash
python3 cad/scripts/generate_diffuser_sample.py
```

Le script génère un STL propre (zéro dépendance externe, Python standard uniquement) ajusté à :
- la largeur de ta planche / tes rubans LED,
- la profondeur de l'emboîtement latéral,
- la distance LED → diffuseur (`18 mm` conseillé pour du 60 LED/m, `12 mm` suffit pour du 144 LED/m),
- la hauteur du tronçon (à imprimer en plusieurs segments empilés selon le volume Z de ton imprimante).

---

## 3. Autres pièces 3D incluses (`cad/stl/` & `cad/freecad/`)

| Pièce | Fichier STL | Rôle |
| :--- | :--- | :--- |
| Panneau de contrôle | `control_panel_cover-Body.stl` | Façade blanche vissée sur la base bois (boutons + micro + LED témoin) |
| Empreinte alimentation | `empreinte_connnecteur_alim-Body.stl` | Logement propre pour le connecteur DC 5V / 12V |
| Jonction base / bande | `jonction_base_bande-Body.stl` | Maintien mécanique entre la base et le pilier |
| Cache câble bas | `cache_cable_tenon_bas-Body.stl` | Passage discret des fils en bas de structure |
| Capot tenon haut | `cover_tenon_haut-Body.stl` | Finition supérieure du pilier |
