__update_table = {
	"scpt/update.lua",
	"scpt/c-init.lua",
	"scpt/player.lua",
	"scpt/spells.lua",
	"scpt/s_aux.lua",
	"scpt/f_telekinesis.lua",
	"scpt/f_speed.lua",
	"scpt/f_mind.lua",
	"scpt/f_sense.lua",
	"scpt/f_saber.lua",
	"scpt/f_healing.lua",
	"scpt/f_protection.lua",
	"scpt/f_lightning.lua",
	"scpt/f_choke.lua",
	"scpt/f_rage.lua",
	"scpt/f_jedimaster.lua",
	"scpt/f_sithmaster.lua",
	"scpt/f_found.lua",
	"scpt/f_passive.lua",
	"scpt/forms.lua",

	"scpt/meta.lua",
	"scpt/xml.lua",

	"scpt/audio.lua",
	"scpt/guide.lua",

	"scpt/classes.lua",
	"scpt/races.lua",
	"scpt/traits.lua",
	"scpt/attributes.lua",
	"scpt/bpr.lua",
	"scpt/mimicry.lua",
	"scpt/runecraft.lua",
	"scpt/activations.lua",
}

function update_client()
	local k, e

	for k, e in __update_table do
		remote_update_lua(Ind, e)
	end
end
