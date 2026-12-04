# Project-4---Yessick-Hasting-CS-201

# CS 201 Project 4 — Nota Hospital

## How the simulation works

The program loads fictional patients and doctors from CSV files. Each click on **Next tick** processes one simulated hour, starting at tick 0. Patients scheduled for the current tick arrive together. A waiting patient who reaches their time limit goes up one condition level, to a maximum of 10. If their condition changes, the triage queue is rebuilt. It serves the highest condition first, followed by earliest arrival. Patients tied on both use their name, age, and date of birth to break the tie.

The simulation then finishes due treatments and assigns waiting patients to available doctors. Doctors only start new visits during their shift. They finish an existing visit even if their shift ends first. Treatment takes a minimum of one tick and uses the formula `max(1, 3 + condition - doctor skill)`.

The SFML window shows the waiting queue, doctor shifts and assignments, record lookup, and events for the current tick. At tick 5 in the supplied data, Isaac Brown and James Moore arrive together. James enters with condition 10 and Isaac with condition 9, so James has the higher triage priority.

## Project 4 additions

1. **B-tree deletion on discharge.** The patient B-tree indexes active visits. When a doctor discharges a patient, the simulation removes their key from the tree and keeps the record in discharge history. Deletion borrows from siblings or merges children to keep nodes within their key limits. If the root becomes empty, its only child takes its place, or the tree becomes empty. The Lookup tab searches active patients first and checks discharge history when the active search misses.
2. **Treatment completion queue.** When a doctor starts a visit, the simulation adds a completion event to a min-heap. It processes events in order of finish tick, using insertion order to break ties. At each tick, it reads the earliest event and processes the events that are due. This avoids scanning the doctor records to discover which treatments are ready to finish.
3. **Statistics tab.** The new SFML tab plots how many waiting patients are at each condition level from 0 to 10. It shows the number of completed visits and the average and longest wait among those visits. Wait is measured from arrival to the start of treatment. Before the first discharge, the wait summaries show N/A.

## B-tree degree

Both trees default to minimum degree `t = 3`. Each non-root node holds two to five keys and may have up to six children. This suits the supplied dataset and makes splits and deletions observable without a large dataset. The degree can be changed from the command line.


## Team Contributions

- Kevin worked on the original hospital simulator for Project 3 and helped develop the Project 4 updates.
- Justin worked on the original hospital simulator for Project 3 and helped develop the Project 4 updates.
- Besong Obenofunde built and ran Project 4 in Ubuntu/WSL and tested that the Lookup tab could still find a patient after discharge.

## Build and run

Use a C++17 compiler, Make, SFML **2.x or 3.x** development headers and libraries, and a graphical session. On Ubuntu/WSL these dependencies are available as `build-essential`, `libsfml-dev`, and `fonts-dejavu-core`. WSL needs graphical app support to open the window.

```sh
make
./hospital
```

From the project folder, the default files are `patients.csv` and `doctors.csv`. To use different inputs, a different degree, or a different TrueType font, supply arguments in this order.

```sh
./hospital patients.csv doctors.csv 3 /path/to/font.ttf
```

Use **Next tick** or **Space** to advance time. In Lookup, type a composite key such as `Zara Patel, 53, 1973-11-02` and press **Enter**. Press **Esc** to close the window.

The class diagram is in `UML.svg`. If submitting via GitHub, tag the commit containing the final files `SUBMISSION-PROJECT-4`.
