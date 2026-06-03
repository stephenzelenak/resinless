#include "artifact.h"

#include <szlib.h>

int main()
{
    using namespace genshin;
    Artifact test_artifact = generate_artifact(Rarity::five_star);

    print_artifact(test_artifact);
    level_artifact_to_20(test_artifact);

    print_artifact(test_artifact);

    return 0;
}

