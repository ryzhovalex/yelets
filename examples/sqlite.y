// relative import
sqlite = @import("sqlite/db")  // imports `./sqlite/db.y`
// global library import
time = @import(":time")

configuration = {
    url = "sqlite://data.db"
    debug = true
}

    hello = fn(name) {
    // Function blocks return their last statement instead of their binding-map.
    // Whether a block is a function or a value is decided contextually.
    f"hello {name}"

    // Even this will work as a return (value of a will be returned):
    // a = f"hello {name}"
}

convert_activity = fn(activity) {
    // in such case last statement is a block — so it is returned
    {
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
