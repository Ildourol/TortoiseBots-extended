<!-- Describe a feature you are going to build. Every pull request needs one of these (or a bug report) first. Title: [spec][area]:<short title> -->

This issue is the contract for the change: the pull request is checked against it, and only a finished
feature goes into `dev`. Write it for a player, not for the code. See CONTRIBUTING.md.

### What does it do? (required)
<!-- In player words. What changes in game, and for whom (hired companions, the random bot pool, all bots)? -->

Warlocks soulstone the group healer out of combat; the tank or the leader if there is no healer.

### Why? (required)
<!-- The problem it solves, or the idea issue it comes from (#123). -->

### How is it turned on and used? (required)
<!-- The command, and for a big new feature the config key that turns it on (off by default). Fixes and small improvements need no key. -->

Command: .bot ...
Config: AiPlayerbot.Something = 0 (default off)

### What it does not cover (required)
<!-- What is left out on purpose, or comes later. If it needs several pull requests, name the feature branch they go to. -->

### How will it be tested? (required)
<!-- What you will check, and where (unit test, build, in game). -->

/label ~enhancement
