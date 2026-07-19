*Ce projet a été réalisé dans le cadre du tronc commun à l'École 42 Marseille.*

# Codexion

---

## 📚 Navigation

**[🇬🇧 English Version](README.md)** | **[🇫🇷 Version Française](README_FR.md)**

---

![C](https://img.shields.io/badge/C-99-blue) ![Threads POSIX](https://img.shields.io/badge/Threads%20POSIX-green) ![Makefile](https://img.shields.io/badge/Makefile-orange)

## Description

Codexion simule plusieurs codeurs en compétition pour des dongles USB limités afin de compiler du code quantique. Chaque codeur est un thread POSIX ; les dongles sont des ressources partagées protégées par des mutex. La simulation supporte l'ordonnancement FIFO et EDF via une file de priorité personnalisée (tas binaire). Elle s'arrête quand tous les codeurs ont compilé `number_of_compiles_required` fois ou que l'un d'eux fait un burn-out.

## Architecture

```mermaid
graph LR
    P[parse_config] --> I[init_all]
    I --> R[run_hub]
    R --> CL[cleanup]
    R --> CT[Coder Routine ×N]
    R --> MT[Monitor Routine ×1]
    CT -->|opérations dongle| HUB[hub.c]
    HUB -->|tas| Q[queue.c]
    CT -->|utilitaires| U[utils.c]
    MT -->|moniteur| M[monitor.c]
    HUB --- D[t_dongle · mutex · tas]
    CT --- C[t_coder · état · compile_done]
    MT --- C
    CT --- H[t_hub · hub_mutex · hub_finished]
    MT --- H
```

## Instructions

```sh
cd coders && make
./codexion 4 800 200 200 200 5 100 fifo
./codexion 4 800 200 200 200 5 100 edf
```

Arguments :

- `number_of_coders`  -  nombre de codeurs
- `time_to_burnout`  -  temps avant burn-out (ms)
- `time_to_compile`  -  temps de compilation (ms)
- `time_to_debug`  -  temps de débogage (ms)
- `time_to_refactor`  -  temps de refactorisation (ms)
- `number_of_compiles_required`  -  nombre de compilations requis
- `dongle_cooldown`  -  temps de refroidissement dongle (ms)
- `scheduler`  -  `fifo` ou `edf`

## Cas bloquants gérés

- **Prévention d'interblocage**  -  acquisition ordonnée des dongles (index min en premier). Les deux codeurs prennent le dongle le plus bas avant le plus haut, brisant l'attente circulaire.
- **Prévention de famine**  -  chaque dongle a une file de priorité (tas binaire) qui sert les requêtes par ordre d'arrivée (FIFO) ou par échéance (EDF).
- **Respect du cooldown**  -  suivi via timestamp `last_release_time`, appliqué pendant la boucle d'attente.
- **Détection précise du burn-out**  -  thread moniteur dédié qui vérifie toutes les 1 ms.
- **Sérialisation des logs**  -  toutes les sorties passent par un mutex `log_mutex`.
- **Arrêt thread-safe**  -  le flag `hub_finished` protégé par `hub_mutex` est vérifié par les codeurs avant tout changement d'état.

## Mécanismes de synchronisation

- **Mutex par dongle** (`pthread_mutex_t`)  -  protège l'état du dongle.
- **Hub mutex** (`hub_mutex`)  -  protège l'état global partagé.
- **Log mutex** (`log_mutex`)  -  sérialise les appels `printf`.
- **Tas binaire**  -  implémente la logique FIFO/EDF.
- **Variable conditionnelle + timeout 1 ms**  -  remplace le polling.
- **Thread moniteur**  -  thread dédié qui vérifie les échéances toutes les 1 ms.

### Exemples de race conditions

| Scénario | Prévention |
|---|---|
| Deux codeurs prennent le même dongle | Chaque dongle a son propre mutex |
| Un codeur lit `hub_finished` pendant que le moniteur écrit | Accès sous `hub_mutex` |
| Entrelacement des logs | Tous les `printf` passent par `log_mutex` |

## Ressources

- [Threads, mutex et programmation concurrente en C - CodeQuoi](https://www.codequoi.com/threads-mutex-et-programmation-concurrente-en-c/)
- [POSIX Threads Programming (LLNL)](https://hpc-tutorials.llnl.gov/posix/)
- [Binary Heap (Wikipedia)](https://en.wikipedia.org/wiki/Binary_heap)
- [man7.org  -  pthreads(7)](https://man7.org/linux/man-pages/man7/pthreads.7.html)

### Utilisation de l'IA

L'IA a été utilisée pour la compréhension de l'architecture, l'explication des concepts de synchronisation, le débogage et la rédaction de cette documentation. Toutes les décisions d'architecture ont été prises par l'auteur humain.
