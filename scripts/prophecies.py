"""Original prophecy lines for the pocket oracle.

Two sources, both written for this project (no copied text):
  1. HAND: lines written one by one.
  2. A phrase grammar that recombines original fragments into thousands more.
Output: data/prophecies.txt, one line each, shuffled, deduplicated.

House rules for the voice: second person, eerie, ambiguous, never a direct
threat, no death sentence on the spectator, nothing cruel. Under ~140 chars.
"""
import random, sys

HAND = """
The door you closed last winter has not forgotten the sound of your hand.
Someone is saying your name in a room you have never entered.
What you lost will come back wearing a different face.
Do not answer the third knock.
The candle knows how long you have left to decide.
A letter is crossing the dark toward you. Do not burn it unread.
Your shadow arrived a moment before you did.
The house remembers the night you stopped believing.
There is a key in your past that still fits a lock in your future.
The quiet one at your table sees further than you think.
Something old has been waiting for you to be ready. You are almost ready.
Count the steps on your stair tonight. There will be one more.
You will hear music where no music should be. Follow it no further than the door.
A stranger will return what you never knew was taken.
The clock in your house runs a little slow. It is waiting for you.
What you buried was not as deep as you believed.
The mirror has been patient with you. Its patience is ending.
Before the moon is full, an old promise will ask to be kept.
You have walked past the sign three times. Look again.
The cards were shuffled long before you were born.
Someone you trusted once will speak of you kindly in the dark.
Your luck has been sleeping. Tonight it turns over.
A name you have forgotten is written somewhere in your hand.
The wind outside your window carries a message meant for you alone.
Take the long road home. The short one is occupied.
An empty chair at your next gathering is not as empty as it looks.
You will find a coin where no coin should be. Keep it.
The answer you seek is folded inside a question you are afraid to ask.
Three ravens, one silence, and then the news you have been waiting for.
The dead do not envy you. They are only curious.
Leave a light on tonight. Not for you.
The stranger with gray eyes is not a stranger.
Your oldest fear has grown tired. Soon it will let you pass.
What the lantern hides, the morning will reveal.
A photograph in your keeping has changed. Look closely.
The thing you are dreading is smaller than its shadow.
You were followed here by something kind.
Somewhere a bell is ringing for a choice you have not yet made.
The book you never finished remembers where you stopped.
Do not trust the first warm day. Trust the second.
A hand will reach for yours across a crowded room. Take it.
The garden at night is speaking. It speaks of you.
Your reflection blinked first. Remember that.
You carry a small darkness that is not yours. Set it down at the crossroads.
An old debt will be forgiven by someone who never said it was owed.
The rain is writing your name on the glass. Read it before it runs.
Something you said in anger has been asleep in a drawer. Open it gently.
The owl has seen your future and does not seem worried.
One door closes in silence. Another opens with a sigh.
Whatever whispered to you as a child is still nearby.
The road ahead bends toward a house with a red door.
There is a song you will hear twice before the month ends. The second time, listen.
The ashes still hold a little warmth. So does the past.
You will be asked a question at midnight. Answer honestly.
Beneath your floor, the old foundations are shifting in your favor.
A stranger's kindness will cost you nothing and change everything.
The fog will lift on the morning you finally decide.
Your name has been spoken at a table of candles. It was spoken fondly.
What wakes you at three in the morning is only trying to help.
The spider in the corner has been weaving your good fortune.
A loose thread in your life is about to be pulled. Let it unravel.
The ferryman has no business with you yet.
You have a visitor who only comes when the house is quiet.
There is a room in your heart you have kept locked. The key is under the rug.
The last card you turn will be the first one you remember.
Someone far away just thought of you and smiled.
The bones say yes. The bones rarely say yes.
Your future is not written. It is merely sketched in pencil.
An object you once gave away is trying to find its way home.
The next stranger to touch your shoulder carries a warning. Heed it.
Ink spilled long ago has dried into a map. Follow it.
You will dream of water. When you wake, call the one you miss.
The cellar holds nothing to fear but your own echo.
A small mistake will open a large door.
The hour of the wolf will pass you by this year.
Your patience has been noticed by things that keep accounts.
The moth at your window has come a very long way to see you.
You are standing at the edge of a story that has not been told.
The lock was never the problem. You were holding the wrong key.
Something beautiful is coming. It will arrive in black.
Every candle you have ever lit is still burning somewhere.
Do not sign the next thing without reading it twice.
The silence after the storm will tell you what the storm could not.
An old friend is about to become a new one.
Your heart has been keeping a secret from your head. Soon they will talk.
A crow will leave you a gift. Do not refuse it.
The thing beneath the bed moved out years ago. It sends its regards.
There is gold in the ground you are afraid to dig.
What you hear in the walls is only the house growing older with you.
You will cross a threshold before the season turns.
Tonight the stars arrange themselves in your favor. Barely.
A whisper will travel farther than any shout you have ever made.
The portrait in the hall has been watching over you.
You will meet yourself coming the other way. Be polite.
The longest night of your year is already behind you.
A single match will light a very large room.
Your past has packed its bags. Let it leave.
The well is deeper than it looks, and the water is sweet.
Someone is keeping your chair warm in a place you have not yet been.
The thirteenth hour belongs to you.
Fortune turns her face toward the patient and the bold. You are one of these.
The wax will drip three times before your wish is heard.
The spirits find you interesting. That is rarely a bad sign.
A door you thought was painted on the wall will open.
You will laugh at something that once kept you awake.
The trees remember the child you were.
A gift wrapped in brown paper holds more than it seems.
The crossroads are calling. Pick the path with the fewer footprints.
Your luck is a black cat. It will cross your path on purpose.
In the year to come, a stranger will become a keeper of your secrets.
The lamp will flicker when the right person enters.
What you planted in the dark is beginning to grow.
Wait for the third sign. You have already seen two.
A voice from the next room will say exactly what you needed to hear.
Your fear is a locked door with no house behind it.
Before you sleep tonight, say thank you to the dark.
The river knows where you are going. It is in no hurry.
Something you misplaced is closer than your own hand.
A letter you never sent was read anyway.
You will be remembered for a kindness you have already forgotten.
The chimney carries your wishes up to whoever is listening.
Your next mistake will be the luckiest of your life.
The oracle has seen your path. It does not end where you think.
Someone has been lighting candles for you. You will learn who.
A cold draft in a warm room means you are not alone, and that is fine.
The moon is keeping an eye on you tonight.
An unexpected visitor will bring news from a forgotten year.
The hand that wrote this knew your name before you came.
You will find what you are seeking in the last place, which is also the first.
A hidden staircase in your life leads up, not down.
The deck remembers every hand it has dealt you.
Your card is waiting at the bottom of the pile, and it is patient.
Sleep with the window cracked. Something wants to say goodnight.
The house on the hill has been expecting you for years.
A black feather on your path means the way is clear.
Not every haunting is a curse. Yours is a blessing in disguise.
The fortune you fear and the fortune you want are the same fortune, seen in different light.
In the coming weeks, an old lock will finally give way.
You have been chosen by something that rarely chooses.
The silver in your pocket will double before the frost.
A song you hum without knowing why is a message. Hum it again.
The past is a guest. Be gracious, then show it the door.
Look for the stranger who knows the words to the old song.
The bell in the empty tower rang once for you.
Something in the attic is rooting for you.
The coming dawn will smell of rain and good news.
Two paths. One lantern. Trust the light, not the path.
There is a reason the dog will not enter that room. It is guarding you.
You are owed a small miracle. Collect it soon.
The fortune teller lied to you once. This one will not.
Darkness is only the world with its eyes closed.
You are about to remember a dream you forgot you had.
The wind changed direction when you walked in. Take that as a yes.
A secret kept too long becomes a ghost. Let yours go free.
Something you called coincidence was not.
The next full moon will find you braver than this one did.
The key you need is already on your ring. Try them all.
You will be lucky with numbers ending in seven.
Do not look back on the stairs tonight. Nothing is there, and that is the point.
The candle you light tomorrow will burn longer than expected.
Every shadow in this room is leaning toward you. They like you.
A fortune once lost in the river is drifting back downstream.
The quietest voice in your life will soon become the loudest.
You are the answer to a question someone has been asking for years.
Watch for a white moth. It brings word from someone who loved you.
The thing you are about to do is the thing you were always going to do.
Before the next new moon, a door will open that you did not know was there.
The old clock will stop at the moment you make your choice.
There is a reason you came here tonight. You will know it by morning.
Somewhere a candle has your name on it. It is not yet lit.
Who taught you to fear the dark? Ask them what they saw.
The empty house across the road is not empty. It is waiting.
You were never as alone as you believed. Someone stood just behind the light.
Every lock you meet this year will open on the second try.
Do not whistle after dark this week. Something likes the tune.
Your grandmother's hands are guiding yours. Let them.
A rose left on a grave will bloom again in your window.
The letter you are waiting for was written years ago.
Go back for what you left at the old house. It is still there.
The thing you call bad luck is only an old friend in a poor disguise.
Wear something black on Thursday. You will understand why.
There is a staircase in your dreams. Climb it tonight.
Your name was carved into a tree long before you were born.
The cat at the window has been reporting on you. The report is favorable.
Speak kindly to the mirror. It has been lonely.
You have one unopened door left. It opens inward.
The sea gave something back this morning. It was meant for you.
A ghost in a gray coat will hold a door for you. Thank him.
You will be lucky in small rooms and unlucky in large ones.
Under the third floorboard, a promise. Under the fourth, a warning.
Do not lend your shadow to anyone this month.
A clock that stopped long ago will start again when you walk in.
The forest is quiet because it is listening to you.
What you wished for at twelve years old is still on its way.
Your laughter echoes in a house you have not yet visited.
The hour between three and four belongs to you. Use it.
Someone you have not met is already grieving your leaving. Stay a while.
Tonight a dream will hand you a key. Do not wake before you take it.
The person who hurt you is still carrying it. You may set yours down.
There will be a stranger at a wedding. Ask him the time.
An old song will play in a shop. Stop and listen to the words.
The ravens have gathered. They have decided in your favor.
A door will slam in a house with no wind. It is only saying hello.
You will find a black ribbon tied where no hand could reach.
Burn the letter, keep the ashes, and wait for spring.
The road you avoided has been repaired.
Your reflection has been practicing your smile. Use it.
Something below the frost is sleeping. Let it sleep.
The lights will flicker when you speak the truth. Watch for it.
A hand you have never held is waiting to shake yours.
There is a photograph of you that you have never seen.
The last person to sit in your chair left you a blessing.
Do not count the crows. They hate being counted.
You will meet a woman who knows your mother's maiden name.
You will meet a man who has dreamed of your face.
Three days from now, the weather will turn and so will your luck.
The deck has already chosen. You are only catching up.
Someone kept a secret for you. Soon they will give it back.
The fire you started long ago is keeping someone warm.
You will open a book to the exact page you needed.
Keep a coin in your left shoe. The road will know you.
The quiet will break in the middle of the night. Let it.
Your future smells of old paper and cold rain.
Something that was lost at sea is walking home.
A single light in a dark window is burning for you.
What follows you home tonight is only your own good fortune.
Leave the gate unlatched. A visitor is coming.
You have walked these halls before, in another coat.
A bell will ring once on a still night. That is your answer.
You will dream of a staircase that goes down forever. Climb up instead.
Pay attention to the fourth stranger who smiles at you.
The ground beneath your house is old and it is fond of you.
The weathervane is pointing at your heart. It is never wrong.
Do not open the window at midnight. Open it at one.
A hymn you have forgotten will come back to you in a crowded place.
The ghost of a good decision is still walking your hallways.
Your heart knows the answer. Your hands are only waiting for permission.
A frost flower on your window is a message. It reads yes.
The old man at the end of the street knows something about your future.
Your next door will be blue.
The shadows are longest in the hour you are bravest.
A dog will follow you for a block. It is guarding you.
There is a reason you keep finding feathers.
A borrowed book will change the way you see the dark.
Something that frightened you as a child is now afraid of you.
The bridge you burned has been quietly rebuilt.
You will smell lilacs where no lilacs grow. Someone is near.
In a crowded room, one person will be looking only at you.
The thing you are dreading has already been forgiven.
Tonight, before you sleep, count backward from thirteen.
The moon will come through your window at an angle it never has before.
You will hold a candle in a room full of strangers and feel at home.
An old key will turn up in a coat pocket. Keep it near the bed.
The spirits are not finished with you. That is good news.
Every crack in your past is letting in a little light.
A friend from long ago is about to say your name in a dream.
You will hear your name in the wind. Answer only once.
The thing under the stairs has moved on. It left you something.
You will taste salt on the wind. A voyage is coming.
There is a seat for you at a table lit by candles. Accept the invitation.
The rain on your roof tonight is counting your blessings.
Something buried in the garden is ready to be found.
You will not lose what you are most afraid of losing.
The oracle has seen your next year. It is better than this one.
The stars you are under tonight were watching when you were born.
You have been given a second chance. It looks like an ordinary Tuesday.
The phone will ring once and stop. That was the past saying goodbye.
Your fortune is folded in half. Open it slowly.
A cold spot in a warm house means a grandmother is checking on you.
Look twice at the next black car. The driver knows the way.
You will find the right words exactly when you stop looking for them.
Every door you have closed was closed for a reason. Trust the old you.
The night is long, but it is on your side.
There is someone who still keeps your letters. They read them in winter.
The bird at your window is not a bird.
Your luck is hiding in the last place you would look. Look there.
In the deep of winter, something warm will arrive.
The dead have opinions about your choices. They mostly approve.
The music box in the attic will play one more time. Listen to the end.
Look for your answer in a reflection on dark water.
You will win something small and lose nothing at all.
The lamp you leave burning will guide someone home.
Do not trust the calendar. Trust the moon.
A fox will cross your path. Be clever this week.
What you think is the end is only the intermission.
You have been chosen to carry a secret. Carry it lightly.
A stranger's watch will stop when you shake hands. Both of you will smile.
The old woman in your dream was telling the truth.
A little darkness keeps the light honest. You have just enough.
Before the snow melts, you will make a promise you intend to keep.
Your shadow is longer than it was last year. You have grown.
The thing you lost in the fire was never really yours.
Someone in the audience tonight is thinking about you right now.
You will soon receive a gift with no return address.
Hold your breath when you pass the cemetery. Not for fear. For courtesy.
The last page of your story has not been written. Neither has the next.
Whatever was knocking has stopped. It found what it needed.
The ink on your future is still wet.
The spirits recommend patience, a warm coat, and a little mischief.
You will find a white stone. Put it in your pocket and forget it.
Tonight the house will settle, and so will you.
The woods remember every promise made beneath them. Keep yours.
The oracle sees a red door, an open hand, and a long table.
Something is coming over the hill. It is carrying good news slowly.
The answer is no. The answer will be yes in the spring.
A traveler will bring you a story that is really about you.
Do not sweep the floor tonight. Let the dust keep its secrets.
Your keys will go missing exactly once. They will be somewhere important.
The night shift of the universe is working on your behalf.
A spider will build its web across your doorway. Walk around it.
There is an old debt in the stars, and it is owed to you.
The lighthouse keeper has seen your ship. It is coming in.
Someone is wearing your old coat and thinking good thoughts about you.
Your fear has the shape of a door. Knock on it.
The ghost in your house is shy. Say good morning.
You will hear an owl at noon. Do not be alarmed. Be ready.
Tonight the candle will lean toward you. That is a good sign.
The card you need is already in the deck. It always was.
"""

# ---------- grammar ----------
OPEN = [
    "Before the moon is full,", "Before the next new moon,", "Within three nights,", "At the turning of the year,",
    "When the candle gutters,", "At the hour no clock admits,", "When the frost returns,", "Before the season turns,",
    "On a night without stars,", "When the rain begins,", "After the third bell,", "When the house is quiet,",
    "At the edge of sleep,", "Before you reach home tonight,", "When the wind changes,", "In the coming weeks,",
    "Before the leaves fall,", "When the last light leaves the window,", "Soon,", "Sooner than you think,",
    "On the seventh day,", "At midnight,", "Just before dawn,", "When you least expect it,", "In a borrowed hour,",
    "Before the ink is dry,", "When the dogs fall silent,", "Under a waning moon,", "At a crossroads you will not recognize,",
    "When the mirror fogs,",
]
SUBJ = [
    "a stranger with cold hands", "an old letter", "a forgotten key", "the quiet one", "a black cat", "a white moth",
    "a voice from the next room", "someone you once trusted", "a name you have forgotten", "the empty chair",
    "a crow", "a bell no one rings", "the house you grew up in", "an unopened door", "a familiar song",
    "a coin of old silver", "your own reflection", "the portrait in the hall", "a lantern in the fog",
    "a debt long forgotten", "the last card", "a promise you made as a child", "a figure at the window",
    "a knock with no hand behind it", "the oldest clock you own", "a ribbon of smoke", "a lost glove",
    "the wind at your back", "a dream you abandoned", "a candle left burning", "an old friend",
    "the stranger in gray", "a shadow that is not yours", "a book left open", "a whisper in the walls",
    "a cold draft", "a black feather", "the river", "the owl", "a ring that will not come off",
    "the one who keeps your secrets", "a sealed envelope", "the house on the hill", "an unfinished song",
    "the third knock", "a photograph you do not remember taking", "the thirteenth guest", "a single match",
    "the bone-white moon", "a door painted shut", "the lamp in the window", "an echo with your voice",
]
VERB = [
    "will find you", "will return to you", "will ask for you by name", "will remember you", "will open for you",
    "will speak your name", "will lead you home", "will wait for you", "will choose you", "will follow you, gently",
    "will call to you", "will knock once", "will come back changed", "will show you the way", "will keep your secret",
    "will cross your path", "will forgive you", "will settle an old account", "will bring you good news",
    "will leave a gift on your threshold", "will light the way", "will whisper the answer", "will turn in your favor",
    "will remember what you forgot", "will reveal what was hidden", "will knock twice and then fall silent",
    "will arrive without warning", "will ask a question only you can answer", "will set something free",
    "will undo a knot you tied long ago",
]
TAIL = [
    "Do not be afraid.", "Let it in.", "Do not answer at once.", "Listen closely.", "Say nothing.",
    "Leave a light on.", "Count to thirteen.", "Do not look back.", "It means no harm.", "Be ready.",
    "Keep your hands open.", "Remember this receipt.", "Trust the cold.", "Answer kindly.", "Close no doors.",
    "Watch the candles.", "Keep the window cracked.", "It has waited long enough.", "You will know it by the silence.",
    "It is overdue.", "The cards agree.", "The dead approve.", "Nothing more can be said.", "That is all the oracle will say.",
    "You will know what to do.", "Smile when it happens.", "Thank it.", "It is not a coincidence.",
    "Pay attention to your hands.", "Tell no one until it is done.",
]
NOUNS = ["the dark", "the fog", "the cellar", "the attic", "the old house", "the woods", "the river", "the stair",
         "the crossroads", "the garden at night", "the long hallway", "the locked room", "the deep well",
         "the church yard", "the empty theater", "the frozen lake", "the candlelight", "the old mirror",
         "the hollow tree", "the north road"]
THING = ["a key", "an answer", "a door", "a name", "a gift", "a promise", "a letter", "a song", "a secret",
         "an old friend", "a small fortune", "a second chance", "a warning", "a mirror", "a map", "a lantern",
         "a lost hour", "a familiar face", "a silver coin", "a sealed box"]
ADJ = ["patient", "hungry", "kind", "restless", "old", "cold", "quiet", "watchful", "curious", "tired", "awake",
       "listening", "gentle", "ancient", "faithful", "uneasy", "loyal", "lonely", "honest", "nameless"]
OMEN = ["a raven", "three crows", "a broken mirror", "a black cat", "a moth at the window", "a guttering candle",
        "a stopped clock", "a white owl", "a spider's web", "a cold wind", "a knock at night", "a falling star",
        "a dropped card", "a cracked bell", "a red sky", "a howl far off"]
FEELING = ["fear", "regret", "doubt", "grief", "anger", "worry", "longing", "silence", "hesitation", "envy"]
PLACE = ["a room you have never entered", "a house with no address", "a theater with no audience",
         "a town that is not on the map", "the bottom of an old trunk", "a drawer you never open",
         "a church with no bells", "the space behind the mirror", "a train station at night",
         "an inn at the end of the road", "a garden gone wild", "the back of an old photograph"]

FRAMES = [
    lambda r: f"{r.choice(OPEN)} {r.choice(SUBJ)} {r.choice(VERB)}.",
    lambda r: f"{r.choice(OPEN)} {r.choice(SUBJ)} {r.choice(VERB)}. {r.choice(TAIL)}",
    lambda r: f"{cap(r.choice(SUBJ))} {r.choice(VERB)}. {r.choice(TAIL)}",
    lambda r: f"{cap(r.choice(SUBJ))} {r.choice(VERB)} {r.choice(['before the frost', 'by the next full moon', 'within the month', 'before you sleep tonight', 'in the hour before dawn', 'when you stop looking', 'sooner than you would like', 'on a Thursday'])}.",
    lambda r: f"Something {r.choice(ADJ)} waits for you in {r.choice(NOUNS)}. {r.choice(TAIL)}",
    lambda r: f"Look for {r.choice(THING)} in {r.choice(NOUNS)}. {r.choice(TAIL)}",
    lambda r: f"You will find {r.choice(THING)} in {r.choice(PLACE)}.",
    lambda r: f"You will find {r.choice(THING)} where you left your {r.choice(FEELING)}.",
    lambda r: f"Beware of {r.choice(OMEN)} and {r.choice(SUBJ)}. One of them is lying.",
    lambda r: f"When you see {r.choice(OMEN)}, {r.choice(['make your choice', 'turn left', 'say yes', 'say nothing', 'go home', 'light a candle', 'speak their name', 'close your eyes'])}.",
    lambda r: f"{cap(r.choice(OMEN))} means {r.choice(THING)} is near.",
    lambda r: f"The {r.choice(ADJ)} thing in {r.choice(NOUNS)} knows your name. {r.choice(TAIL)}",
    lambda r: f"Your {r.choice(FEELING)} is {r.choice(['a locked door', 'a candle', 'a guest', 'a shadow', 'a borrowed coat', 'an old map', 'a sleeping dog', 'a cracked bell'])}. {r.choice(['Let it go.', 'It is almost spent.', 'Soon it will leave.', 'Do not feed it.', 'Set it down at the crossroads.', 'It was never yours.'])}",
    lambda r: f"Leave your {r.choice(FEELING)} in {r.choice(NOUNS)}. Take {r.choice(THING)} instead.",
    lambda r: f"Someone in {r.choice(PLACE)} is {r.choice(['saying your name', 'keeping your seat', 'lighting a candle for you', 'writing to you', 'waiting for your answer', 'humming your song', 'holding your card'])}.",
    lambda r: f"There is {r.choice(THING)} in your future and {r.choice(OMEN)} in your past.",
    lambda r: f"Do not trust {r.choice(OMEN)}. Trust {r.choice(SUBJ)}.",
    lambda r: f"The cards have spoken: {r.choice(SUBJ)} {r.choice(VERB)}.",
    lambda r: f"The spirits say {r.choice(SUBJ)} {r.choice(VERB)}. {r.choice(TAIL)}",
    lambda r: f"{cap(r.choice(THING))} is coming to you through {r.choice(NOUNS)}.",
    lambda r: f"Your luck is {r.choice(ADJ)} tonight. {r.choice(TAIL)}",
    lambda r: f"In {r.choice(PLACE)}, {r.choice(THING)} has been waiting for you.",
    lambda r: f"Keep {r.choice(THING)} close. {r.choice(['Keep the dark closer.', 'It will be asked for.', 'You will need it by spring.', 'Someone will try to borrow it.', 'It knows the way home.'])}",
    lambda r: f"{r.choice(OPEN)} you will {r.choice(['open', 'find', 'lose', 'receive', 'refuse', 'remember', 'hear', 'follow'])} {r.choice(THING)}. {r.choice(TAIL)}",
]

def cap(s):
    return s[0].upper() + s[1:]

def main(out="/home/user/oracle/data/prophecies.txt", n_grammar=2400, seed=1729):
    r = random.Random(seed)
    hand = [l.strip() for l in HAND.strip().splitlines() if l.strip()]
    seen, lines = set(), []
    for l in hand:
        if l not in seen: seen.add(l); lines.append(l)
    tries = 0
    while len(lines) < len(hand) + n_grammar and tries < 200000:
        tries += 1
        l = r.choice(FRAMES)(r)
        if len(l) > 140 or l in seen: continue
        seen.add(l); lines.append(l)
    r.shuffle(lines)
    open(out, "w").write("\n".join(lines) + "\n")
    print(f"{len(hand)} hand-written + {len(lines)-len(hand)} grammar = {len(lines)} lines -> {out}")
    return hand

if __name__ == "__main__":
    main(*sys.argv[1:2])
