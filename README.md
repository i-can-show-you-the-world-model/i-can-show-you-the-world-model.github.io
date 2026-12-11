# RSS 2027 workshop website — I Can Show You the World (Model)

Website draft for **I Can Show You the World (Model): Active Sensing, In-Context, and Learning from Interactions**, a proposed half-day workshop at RSS 2027 in Athens. The website covers the research themes, tentative program, contributed papers, speakers, and organizers.

## Preview and edit

Run `python3 tools/preview.py` from the repository root and open `http://127.0.0.1:8000`. The site uses static HTML, CSS, and JavaScript and requires no build step.

- `index.html` contains the workshop copy, schedule, submission information, and profile links.
- `styles.css` controls the layout, typography, and navigation.
- `demo.js` and `assets/` contain the looping hero and site media.

The date range refers to the RSS workshop days. The program and invitee lineup are tentative. The RSS mark comes from the [conference website](https://roboticsconference.org/public/rss2027-favicon.png).

The affiliation strip identifies the organizations represented by the organizers. Wordmarks come from [Carnegie Mellon University](https://brand.cmu.edu/resources/downloads), [ETH Zurich](https://ethz.ch/en.html), [Bosch](https://www.bosch.com/), [Microsoft](https://www.microsoft.com/), and [NVIDIA](https://www.nvidia.com/en-us/about-nvidia/legal-info/logo-brand-usage/).

## Portrait sources

- [Arthur Jakobsson — CMU Robotics Institute](https://www.ri.cmu.edu/ri-people/arthur-jakobsson/)
- [Jonathan Francis — personal site](https://jonfranc.com/)
- [Zuria Bauer — personal site](https://zuriabauer.com/)
- [Marc Pollefeys — Microsoft Research](https://www.microsoft.com/en-us/research/people/mapoll/about/)
- [Romina Mir — Posit speaker profile](https://d3o6mbt339lp6p.cloudfront.net/data-science-hangout/amanda-perez-romina-mir)
- [Jeffrey Ichnowski — CMU Robotics Institute](https://www.ri.cmu.edu/ri-faculty/jeffrey-ichnowski/)
- [Boyang Sun — personal site](https://boysun045.github.io/boysun-website/)
- [Mayank Mittal — personal site](https://mayankm96.github.io/)
- [Tim Engelbracht — personal site](https://timengelbracht.de/)
- [Mario Gomez Andreu — GitHub profile](https://github.com/mgomezandreu)
- [René Zurbrügg — personal site](https://renezurbruegg.github.io/)
- [Hermann Blum — University of Bonn](https://www.moro.uni-bonn.de/people_directory)

## The World Through a Lens

A moving lens reveals three predicted trajectories as a robot drops a ball into a cup. The hero plays a six-second silent loop. The page preloads a WebP still and requests one MP4 when the hero enters view. Reduced-motion and data-saver visitors can play it on demand.

Edit the scene, lens sweep, or trajectory in `tools/render-lens.cpp`. To regenerate both video sizes and their posters, run `sh tools/render-lens.sh` with a C++17 compiler and FFmpeg installed. Rendering happens offline.

## Other demos to render

- **One More View.** An overhead camera sees a tabletop obstacle as one shape. Show two plausible 3D completions in translucent blue, then reveal the side view and keep the prediction consistent with it. Compare camera choices to show why the viewpoint matters.
- **Same Shape, Different Physics.** A robot pushes two visually identical objects, one light and one heavy. Play the initial predicted motion side by side, reveal one probing interaction, then replay the same command with updated predictions.
- **Show Me Once.** Two catches on a small mechanism look identical. A brief demonstration reveals which catch releases the lid. Compare the same frozen policy with and without the demonstration in context.
- **Look, Touch, or Act?** Give visitors one observation before a grasp. A new angle can reveal occluded geometry, a tap can reveal support or motion, and direct action skips the extra observation. This could become a compact interactive comparison with prerecorded branches.
