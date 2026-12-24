# The game's website: picks to go through

A one-page website went online at [feloniousactivity.com](https://feloniousactivity.com) on 24 December 2026, after a yes to the preview. That yes covers the pictures on the page, not other generated pictures or sound. GitHub Pages serves it from the `gh-pages` branch, and the domain's records are at Hostinger. The source is in the project's files under `website/site/`, and `website/publish.sh` there builds and publishes it.

| Choice | Picked | Why | The other option |
| --- | --- | --- | --- |
| Shape | One plain page of HTML, no build step | Any host can serve it, and it's easy to change | A site builder or several pages |
| Pictures | The approved target-look stills, the two seed packets and three contact pictures, labelled as AI-made concept art | It's the look the game aims for, and nobody should take them for gameplay | Wait for real screenshots from Unreal |
| Sound | None | The title music isn't picked yet | A button that plays the title track once it's chosen |
| Age check | A "For adults" line at the bottom | Nothing to click through | A page that asks your age first |
| Visitors | No ads, trackers or sign-up form | The money plan is on hold | A mailing list or a store wishlist link later |
| Hosting | GitHub Pages, on a `gh-pages` branch with no history | Free, and `main` stays clean | A separate repository, or paid hosting at Hostinger |

To check once: **Enforce HTTPS** is ticked under the repository's Settings, Pages. It can only be ticked after GitHub has made the site's certificate.
