-- Tables with descriptive text about the traits, to be displayed
-- during character creation process.

function get_trait_diz(r_title, l)
    local i = 0

    while __traits_diz[i * 2 + 1] ~= nil do
        if __traits_diz[i * 2 + 1] == r_title then
            if __traits_diz[i * 2 + 2][l + 1] == nil then
                return ""
            else
                return __traits_diz[i * 2 + 2][l + 1]
            end
        end
        i = i + 1
    end
    return ""
end

__traits_diz = {

"N/A",
    {"",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",},

"Jedi Master",
    {"The \255uJedi Master\255U has passed the trial. Masters",
    "have more energy and learn Jedi Mastery, with",
    "powers that no other Jedi can use.",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",},

"Sith Master",
    {"The \255uSith Master\255U has passed the trial. Masters",
    "have more energy and learn Sith Mastery, with",
    "powers that no other Sith can use.",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",},

}
