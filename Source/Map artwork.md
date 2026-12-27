# The F9 chart

The two square images in Art/Map were made with OpenAI image generation for this release. They provide an illustrative ground texture and a period airfield apron. Neither is a map of a real location. Keep replacement files square and use the same names in ArtOverrides/Map. For strip.png, centre a single vertical runway between 6% and 94% of the image height. Keep the apron to the right of centre, within 15% of the runway axis.

Flight Deck decodes each image once. It builds seven filtered levels and keeps up to 48 rendered field tiles of 256 by 256 pixels. World coordinates anchor the tiles. The chart draws each strip using its four pavement corners, then adds the live aircraft and route. Pan and extra zoom affect only the local map view. Route labels still depend on which waypoints the game supplies.

No image service runs during flight. The illustrated buildings and parked aircraft supply no targets, collisions or navigational data.
