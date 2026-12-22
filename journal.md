---
title: "BotClock"
github: "https://github.com/Volcar144/BotClock/"
description: "A BLARE alarm clock, modern and meh looking"
created_at: "2026-12-06"
total_time: "23h 42m"
---

# December 7, 2026: Routed the PCB
<!-- fabricate:entry 5084 -->

I routed the PCB, connected all of the components for my alarm clock and ready for assigning all of the connections and making the slikscreen for my pc.
![](https://fabricate.hackclub-assets.com/a159c2ae254f22d7d522fd951433dc80df1caf843d1e82670cbfb5b6c4b5837c/image-png/image.png)

**Total time spent: 1h 18m**

# December 7, 2026 (entry 2): Assigned 3d models and made silkscreen
<!-- fabricate:entry 5092 -->

In this bit I converted a bunch of images so I could put them on my silkscreen. It turned out ok I suppose. I also went and found all of the images so I could get a good 3d render of my pcb

![](https://fabricate.hackclub-assets.com/f08bfdaa5b85180a52731ec23ec93e47ec01fcd3342b5c22c6b30ba14fda0b89/image-png/image.png)


![](https://fabricate.hackclub-assets.com/b80f1d8cb686b95e67a30502a7b47cc802319f08424c77dbb1f698a870e7d1ef/image-png/image.png)

**Total time spent: 54m**

# December 18, 2026: Made the case at last
<!-- fabricate:entry 6749 -->

I really hate cad. Worst time of my life. However, after MANY hours of tutorials and building, I finally came up with a decent design and even added a little slop on the front:
![](https://fabricate.hackclub-assets.com/3db2f0d25993e6af31bfed90659420fb6210d4118b947a8218e2b87b97b89306/image-png/image.png)
Then I realised there was nothing to hold the actual screen in place (because the front is tilted) so I did what a few other people would do and watched some more tutorials and ended up doing this: 
![](https://fabricate.hackclub-assets.com/25b5d49ed26bef44d4f4257f17b2a986e1c245362f6e9bae34b4b0322a945503/image-png/image.png)
Hope you enjoy!

**Total time spent: 7h**

# December 21, 2026: Finished firmware and pushed for submission
<!-- fabricate:entry 7250 -->

This one was my biggest task yet, writing the firmware for my clock. I knew there were 2 things I could do, I could: 1) Build a simple, dumb alarm clock. Or 2) Make a ridiculously overcomplicated Wi-Fi synced alarm clock. I picked 2.
I started off setting up all of my hardware connections in software and using the button debouncing template provided. Then I moved on to setting up wifi. Again I had 2 options: 1) Encode wifi credentials in firmware or 2) Make a setup page and store in preferences. Again I chose 2 so started making the captive portal. This is what it ended up looking like:
![](https://fabricate.hackclub-assets.com/55dc635cde1c83eb556b532106039576c4890ea2b8c8a3cbb8c02c72d2240163/image-png/Botclock-Setup-Mobile.png)
From here I just moved on to making everything else work, alarms buttons etc...
This was pretty boring and not much happened(Despite being the bulk of the code) so I won't bore you with it.
Then I did all the screen stuff and formtted the code ready for submission.

**Total time spent: 14h 30m**
