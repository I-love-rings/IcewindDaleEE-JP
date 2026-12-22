-- Icewind Dale: Enhanced Edition Japanese translation patch
-- 40837/40855: strings that are empty in every other language
-- Adds "Japanese" to Options > Language.  Delete this file to remove it.
do
	local found, pos = false, #languages + 1
	for i, v in ipairs(languages) do
		if v[1] == 'ja_JP' then found = true end
		if v[1] == 'ko_KR' then pos = i end
	end
	if not found then
		table.insert(languages, pos, {'ja_JP', 40837, 40855, 'Japanese'})
	end
end
