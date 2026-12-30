-- The lightsaber forms. They have nothing to do with the Force: everybody who fights with a lightsaber can
-- use them. They are found in temples. What they do is in src/server/forms.c, in the same order.
-- One of them is on at a time. Jar'Kai is on by itself whenever you hold two lightsabers.

FORM_JARKAI = 9
__forms = {}
__forms[1] = { "Form I: Shii-Cho", "The basic form. You hit more often and defend a bit better." }
__forms[2] = { "Form II: Makashi", "The duelist's form. Much better against one enemy, worse against more." }
__forms[3] = { "Form III: Soresu", "Pure defense. You parry far more and deflect bolts, but hit softer." }
__forms[4] = { "Form IV: Ataru", "Fast and acrobatic. One more blow and more dodging, but less armor." }
__forms[5] = { "Form V: Shien", "Deflected bolts go straight back at whoever fired them." }
__forms[6] = { "Form V: Djem So", "Every parry turns into a strike of your own." }
__forms[7] = { "Form VI: Niman", "The balanced form. A bit of everything, and techniques cost less energy." }
__forms[8] = { "Form VII: Juyo", "The most aggressive form. Two more blows, but much less defense." }
__forms[9] = { "Jar'Kai", "One more blow with a lightsaber in each hand, whatever form you use." }

function form_name(n)
	return __forms[n][1]
end
function form_desc(n)
	return __forms[n][2]
end
