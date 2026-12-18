# Use cases

HR Hue turns heart rate into light and switching. The ideas below are grouped by how well the current firmware fits them.

## Training and the gym

The obvious use. Heart-rate zones show up as colour, so you can train by glancing at the room instead of a wrist.

- **Indoor cycling (turbo trainer, spin bike, Zwift-style set-ups).** Put a gradient strip behind or beside the bike. Use the
  *Level bar* pattern to show how far through each zone you are. Switch a fan on automatically as you warm up
  (the *On / off* behaviour, for example on at 130 bpm and off at 120).
- **Rowing machine.** The same set-up works, and the strip is visible in your line of sight without a screen. The fan
  trick matters even more on a rower.
- **Running (treadmill).** Zone colours in front of the treadmill replace a heart-rate display on the console. For outdoor
  running the board must be within Bluetooth range (about 10 m), so this suits a treadmill or a garage.
- **Interval and HIIT sessions.** Set a short hold time so the room changes colour quickly as you cross a zone, and use
  the step-down margin so the colour does not flicker at a boundary.
- **Group or class settings.** Each person needs their own board and heart-rate source, because one board follows one
  device at a time. A shared room colour from one volunteer is possible.
- **Warm-up and cool-down.** Use the *Rest* colour and the lower zones to show when you have recovered enough to start the
  next set.

## At home

- **Breathing and relaxation.** A slow change from orange to blue as heart rate falls gives biofeedback without a screen.
  Brightness-only mode with *follow heart rate* dims a lamp as you settle.
- **Gaming and VR.** Ambient lighting that reacts to your pulse during a tense moment.
- **Streaming and content.** A strip behind the camera that shows your heart rate zone to viewers, or a plug that
  triggers a prop.
- **Presentation and public-speaking practice.** See how your heart rate responds during a rehearsal.
- **Cooling.** Switch a fan or an air cleaner on when your heart rate rises, without touching anything.
- **Kids' sports and physio.** A visible zone target is easier to follow than a number. Ask your physiotherapist before
  using heart-rate targets for rehabilitation.

## Care and wellbeing: use with caution

An idea people raise is ambient awareness for someone who lives alone, such as an elderly relative: a light or plug that
reacts to an unusual heart rate or to a heart-rate source that has gone quiet. The hardware can do some of this today,
but it is **not a medical device** and must not replace a proper alarm or medical advice.

What it can do now:

- **A visible cue for a high heart rate.** An *On / off* light switches on above a chosen rate and off below a lower rate,
  with a hold time so brief spikes are ignored.
- **A cue when the signal is lost.** An *On / off* light has a *signal lost* behaviour (leave, on, or off), and the lights
  can show a *No signal* colour. This can show that the watch has stopped sending, though it cannot tell you why.

What it does not do, and what you would need to add yourself:

- No notifications, texts or phone alerts.
- No logging, history or trend analysis, for example a resting heart rate creeping up over several days.
- No low-heart-rate alarm built in.
- No watchdog for the board itself: if it loses power or Wi-Fi, the lights simply stop changing.

Be aware of the limits:

- Consumer watches and straps are not validated for diagnosis and can miss readings or report wrong values, especially
  during movement or with a poor fit.
- Bluetooth range is short. Someone moving between rooms may drop out of range.
- Many watches stop broadcasting after a while or after a restart, and must be switched back on.
- A light that looks calm can mean the system has stopped working, which is the dangerous failure mode.

If you want this seriously for someone's health, use a certified alarm or monitoring service. HR Hue could sit beside
it as a gentle extra cue. A real alerting feature would need a proper design: a heartbeat so a silent system is noticed, a
notification path, and honest handling of sensor dropout.

## Ideas that need new features

- A schedule or day/night mode, so lights stay dark at night.
- Per-person profiles for shared gyms.
- Logging workouts, or sending heart rate to another system.
- An OLED display on the board showing BPM and state (not implemented).
