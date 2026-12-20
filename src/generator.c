#include <arstd.h>
#include <stdio.h>

/*
"pre-build": [
{
	"type": "script" or "custom",
	"src": [
		"windows:generator.ps1",
		"unix:generator.sh"
	],
	"target": "generated.c", // if type is custom
	"config": {
		"key": "value"
	}
}
]

Thoughts:
1. if type is script, run individual script applicable for the os
2. if type is custom, first check how many source files are applicable for the
os. if it's more than one, amalgamate. if its only one, use the config and
generate the target.
3. before every build generate.
4. during package install, move the dep pre-build block to the global pre-build
block, prefix with "deps/<repo>/"

Concerns:
1. need to check paths, what if script is using ./ for the path, then need to cd
into the dir.
2. should I cd into the dir for the script type prebuild?
*/

typedef struct {
	String *type;
	Vector(String *) src;
} Generator;
