# Yelets
Programming language for vibe scripting.

While Python is great, Yelets aim is to shrink all redundancy in order to reach for cleaner scripting experience, introducing syntax taking applicable ideas from Jai, Odin, Zig, Golang.

But what i'm talking about... i'm just experimenting and researching.

## Syntax
This is just a concept without proof... yet:
```yelets
// relative import
sqlite = @import("sqlite/db")  // imports `./sqlite/db.y`
// global library import
time = @import(":time")

configuration = {
    url = "sqlite://data.db"
    debug = true
}

convert_activity = fn(activity) {
    return {
        name = activity.name + " (converted)"
        priority = activity.priority + 1
    }
}

main = fn() {
    connection = sqlite.connect(configuration.url)
    user = connection.fetch_first("SELECT * FROM users WHERE name = 'alexer'")

    if user.age >= 18 {
        // formatting works like in Python
        @print(f"Hello {user.name}. You're allowed")
        
        connection.execute("INSERT INTO logins (time, user_id) VALUES (?, ?)", time.now(), user.id)

        // instructions can be packed into one line
        connection.commit(); @print("Login successful")
    } else {
        @print("Service is unavailable")
    }
    
    // for-loops work like in Python, except for such special cases where the language
    // picks up the unpacking logic
    for i, activity in user.activities {
        converted = convert_activity(activity)
        // can edit iterated object live because for-loop does assignment to `activity` each step
        user.activities[i] = converted
    }
    
    while user.energy < 100 {
        user.energy++
        // the same effect:
        //   user.energy += 1
        //   user.energy = user.energy + 1
        //   ++user.energy
    }
}
```

## Types
There are 2 types of data: primitive and composite.

Primitive types:
- num
- bool
- str
- null

Composite types:
- list
- map

The types are not specified anywhere in the program — since program structure revelated around maps (as you would see later), every value in the map can be any type.

## Power of Maps
Yelets works around maps. Every variable is a key in the global or local's scope map.

## Built-in functions
Built-in functions always start with a `@`:
- `@print(*message, sep, end)` - allows to print a message, joining given parts
- `@import(path)` - executes a Yelets file from given path, and returns it's members in a map




