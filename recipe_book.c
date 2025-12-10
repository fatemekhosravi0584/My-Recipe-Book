
/* recipe_book_with_save.c
   Recipe Book (C) - complete version with save/load to text file.
   - up to MAX_RECIPES recipes (20)
   - each recipe: title, ingredients (for 2 people), time (minutes), short description, steps
   - list by name (A->Z) or by time (ascending)
   - view a recipe (ask how many people -> scale ingredients)
   - delete a recipe
   - save/load to "recipes.txt" (text format)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAX_RECIPES 20
#define NAME_LEN 100
#define UNIT_LEN 20
#define INGR_NAME_LEN 80
#define MAX_INGR 30
#define STEPS_LEN 1000
#define SHORT_DESC_LEN 300

/* ---------------- Data structures ---------------- */

typedef struct {
    char name[INGR_NAME_LEN];
    double qty;               /* quantity for base servings (2 people) */
    char unit[UNIT_LEN];
} Ingredient;

typedef struct {
    char name[NAME_LEN];           /* recipe title */
    Ingredient ingrs[MAX_INGR];
    int ingr_count;
    int base_servings;            /* baseline, here = 2 */
    int time_minutes;
    char short_desc[SHORT_DESC_LEN];
    char steps[STEPS_LEN];
} Recipe;

/* Global storage */
static Recipe recipes[MAX_RECIPES];
static int recipe_count = 0;

/* ---------------- Helper input functions ---------------- */

/* readLine: safe line reader that strips trailing newline */
void readLine(char *buf, int size) {
    if (!buf || size <= 0) return;
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';
    else {
        /* if the line was longer than buffer, discard rest */
        if (len == (size_t)(size - 1)) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
        }
    }
}

/* readInt: prompt and read an integer in range [min,max] */
int readInt(const char *prompt, int min, int max) {
    char buf[128];
    long val;
    char *endptr;
    while (1) {
        if (prompt) printf("%s", prompt);
        readLine(buf, sizeof(buf));
        if (buf[0] == '\0') { printf("Empty input. Please try again.\n"); continue; }
        val = strtol(buf, &endptr, 10);
        if (endptr == buf || *endptr != '\0') { printf("Invalid integer. Try again.\n"); continue; }
        if (val < min || val > max) { printf("Out of range (%d..%d). Try again.\n", min, max); continue; }
        return (int)val;
    }
}

/* readDouble: prompt and read a double (range min..max) */
double readDouble(const char *prompt, double min, double max) {
    char buf[256];
    char *endptr;
    double val;
    while (1) {
        if (prompt) printf("%s", prompt);
        readLine(buf, sizeof(buf));
        if (buf[0] == '\0') { printf("Empty input. Please try again.\n"); continue; }
        val = strtod(buf, &endptr);
        if (endptr == buf || *endptr != '\0') { printf("Invalid number. Use format like 1.5 or 2\n"); continue; }
        if (!(val >= min && val <= max)) { printf("Out of range (%.2f .. %.2f). Try again.\n", min, max); continue; }
        return val;
    }
}

/* ---------------- Core functions (no file IO) ---------------- */

/* inputIngredients: ask user for number of ingredients and each ingredient:
   quantity (double), unit (string), name (string). Stored baseline = 2 people. */
void inputIngredients(Recipe *r) {
    if (!r) return;
    printf("\nEnter ingredients for 2 people (max %d ingredients).\n", MAX_INGR);
    int n = readInt("How many ingredients? ", 0, MAX_INGR);
    r->ingr_count = 0;
    for (int i = 0; i < n; ++i) {
        printf("\nIngredient %d of %d:\n", i+1, n);
          printf("  Ingredient name (e.g. tomato): ");
        readLine(r->ingrs[i].name, INGR_NAME_LEN);
        if (r->ingrs[i].name[0] == '\0') {
            printf("  Ingredient name cannot be empty. Please re-enter this ingredient.\n");
            --i; continue;
        }
        double q = readDouble("  Quantity (number, e.g. 200 or 1.5): ", 0.0, 1e9);
        printf("  Unit (e.g. g, ml, tbsp, pcs): ");
        readLine(r->ingrs[i].unit, UNIT_LEN);
        if (r->ingrs[i].unit[0] == '\0') {
            strncpy(r->ingrs[i].unit, "pcs", UNIT_LEN);
            r->ingrs[i].unit[UNIT_LEN-1] = '\0';
        }
        r->ingrs[i].qty = q;
        r->ingr_count++;
    }
    r->base_servings = 2;
}

/* addRecipe: collects all data for one recipe and stores it if capacity allows */
void addRecipe(void) {
    if (recipe_count >= MAX_RECIPES) {
        printf("Recipe book is full (max %d). Delete one before adding.\n", MAX_RECIPES);
        return;
    }
    Recipe *r = &recipes[recipe_count];
    printf("\n--- Add new recipe (%d/%d) ---\n", recipe_count+1, MAX_RECIPES);
    printf("Enter recipe title: ");
    readLine(r->name, NAME_LEN);
    if (r->name[0] == '\0') { printf("Recipe title cannot be empty. Aborting add.\n"); return; }

    inputIngredients(r);

    r->time_minutes = readInt("Enter preparation time in minutes (integer > 0): ", 1, 10000);

    printf("Enter short description (one-line): ");
    readLine(r->short_desc, SHORT_DESC_LEN);

    printf("Enter detailed steps (one line or short paragraph): ");
    readLine(r->steps, STEPS_LEN);

    recipe_count++;
    printf("\n✅ Recipe \"%s\" added successfully. Total recipes: %d\n", r->name, recipe_count);
}

/* printIngredientsScaled: prints scaled ingredient quantities for 'people' based on base_servings */
void printIngredientsScaled(const Recipe *r, int people) {
    if (!r) return;
    if (r->ingr_count == 0) { printf("(No ingredients)\n"); return; }
    if (people <= 0) people = r->base_servings > 0 ? r->base_servings : 2;
    double factor = (r->base_servings > 0) ? ((double)people / (double)r->base_servings) : 1.0;
    printf("\nIngredients for %d people (base = %d):\n", people, r->base_servings);
    for (int i = 0; i < r->ingr_count; ++i) {
        double scaled = r->ingrs[i].qty * factor;
        if (fabs(scaled - (long)scaled) < 1e-6) {
            printf("  - %.0f %s %s\n", scaled, r->ingrs[i].unit, r->ingrs[i].name);
        } else {
            printf("  - %.3f %s %s\n", scaled, r->ingrs[i].unit, r->ingrs[i].name);
        }
    }
}

/* listRecipesCompact: prints index, title and time for all recipes in given order (indices array) */
void listRecipesByOrder(const int *order, int count) {
    if (count <= 0) { printf("No recipes stored.\n"); return; }
    printf("\n--- Recipes ---\n");
    for (int i = 0; i < count; ++i) {
        int idx = order ? order[i] : i;
        printf("%2d) %s  (time: %d min, ingredients: %d)\n", i+1, recipes[idx].name, recipes[idx].time_minutes, recipes[idx].ingr_count);
    }
}

/* prepare an indices array sorted by name (A->Z) without changing original array */
void prepareOrderByName(int *outOrder, int count) {
    for (int i = 0; i < count; ++i) outOrder[i] = i;
    for (int i = 0; i < count-1; ++i) {
        for (int j = 0; j < count-1-i; ++j) {
            if (strcmp(recipes[outOrder[j]].name, recipes[outOrder[j+1]].name) > 0) {
                int t = outOrder[j]; outOrder[j] = outOrder[j+1]; outOrder[j+1] = t;
            }
        }
    }
}

/* prepare an indices array sorted by time ascending */
void prepareOrderByTime(int *outOrder, int count) {
    for (int i = 0; i < count; ++i) outOrder[i] = i;
    for (int i = 0; i < count-1; ++i) {
        for (int j = 0; j < count-1-i; ++j) {
            if (recipes[outOrder[j]].time_minutes > recipes[outOrder[j+1]].time_minutes) {
                int t = outOrder[j]; outOrder[j] = outOrder[j+1]; outOrder[j+1] = t;
            }
        }
    }
}

/* viewRecipe: choose recipe (show compact list), ask people, and print scaled ingredients + steps */
void viewRecipe(void) {
    if (recipe_count == 0) { printf("No recipes stored.\n"); return; }
    int order[MAX_RECIPES];
    prepareOrderByName(order, recipe_count); /* show alphabetical to pick from (clearer) */
    listRecipesByOrder(order, recipe_count);
    int pick = readInt("Pick recipe number to view (1..n): ", 1, recipe_count) - 1;
    int real_idx = order[pick];
    int people = readInt("For how many people do you want the recipe? ", 1, 1000);
    printf("\n--- Recipe: %s ---\n", recipes[real_idx].name);
    printf("Time: %d minutes\n", recipes[real_idx].time_minutes);
    if (recipes[real_idx].short_desc[0] != '\0') printf("Short: %s\n", recipes[real_idx].short_desc);
    printIngredientsScaled(&recipes[real_idx], people);
    if (recipes[real_idx].steps[0] != '\0') {
        printf("\nSteps:\n%s\n", recipes[real_idx].steps);
    }
}

/* deleteRecipe: list compact, choose index, remove it by shifting array left */
void deleteRecipe(void) {
    if (recipe_count == 0) { printf("No recipes to delete.\n"); return; }
    int order[MAX_RECIPES];
    prepareOrderByName(order, recipe_count);
    listRecipesByOrder(order, recipe_count);
    int pick = readInt("Pick recipe number to DELETE (1..n): ", 1, recipe_count) - 1;
    int real_idx = order[pick];
    printf("Deleting recipe \"%s\" ...\n", recipes[real_idx].name);
    for (int i = real_idx; i < recipe_count - 1; ++i) {
        recipes[i] = recipes[i+1];
    }
    recipe_count--;
    printf("Deleted. Remaining recipes: %d\n", recipe_count);
}

/* ---------------- File IO: save/load to text file ---------------- */

/* Format (text):
   First line: RECIPES
   Second line: recipe_count (integer)
   For each recipe:
     Title (one line)
     ingr_count (int) (one line)
     For each ingredient:
       qty (as double, one line)
       unit (one line)
       name (one line)
     base_servings (int) (one line)  -- should be 2 normally
     time_minutes (int) (one line)
     short_desc (one line)
     steps (one line)
*/

int saveToFile(const char *filename) {
    if (!filename) return -1;
    FILE *f = fopen(filename, "w");
    if (!f) {
        perror("Failed to open file for saving");
        return -1;
    }
    fprintf(f, "RECIPES\n");
    fprintf(f, "%d\n", recipe_count);
    for (int i = 0; i < recipe_count; ++i) {
        Recipe *r = &recipes[i];
        /* Title */
        fprintf(f, "%s\n", r->name);
        /* ingredient count */
        fprintf(f, "%d\n", r->ingr_count);
        for (int j = 0; j < r->ingr_count; ++j) {
            fprintf(f, "%.6f\n", r->ingrs[j].qty);
            fprintf(f, "%s\n", r->ingrs[j].unit);
            fprintf(f, "%s\n", r->ingrs[j].name);
        }
        fprintf(f, "%d\n", r->base_servings);
        fprintf(f, "%d\n", r->time_minutes);
        fprintf(f, "%s\n", r->short_desc);
        fprintf(f, "%s\n", r->steps);
    }
    fclose(f);
    return 0;
}

int loadFromFile(const char *filename) {
    if (!filename) return -1;
    FILE *f = fopen(filename, "r");
    if (!f) {
        /* No file is not an error: start with empty DB */
        return 1;
    }
    char line[1024];
    if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }
    if (strncmp(line, "RECIPES", 7) != 0) { fclose(f); return -1; }
    if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }
    int count = (int)strtol(line, NULL, 10);
    if (count < 0 || count > MAX_RECIPES) { fclose(f); return -1; }
    recipe_count = 0;
    for (int i = 0; i < count; ++i) {
        Recipe rtmp;
        /* Title */
        if (!fgets(rtmp.name, sizeof(rtmp.name), f)) { fclose(f); return -1; }
        rtmp.name[strcspn(rtmp.name, "\n")] = '\0';
        /* ingr_count */
        if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }
        rtmp.ingr_count = (int)strtol(line, NULL, 10);
        if (rtmp.ingr_count < 0 || rtmp.ingr_count > MAX_INGR) { fclose(f); return -1; }
        for (int j = 0; j < rtmp.ingr_count; ++j) {
            /* qty */
            if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }
            rtmp.ingrs[j].qty = strtod(line, NULL);
            /* unit */
            if (!fgets(rtmp.ingrs[j].unit, sizeof(rtmp.ingrs[j].unit), f)) { fclose(f); return -1; }
            rtmp.ingrs[j].unit[strcspn(rtmp.ingrs[j].unit, "\n")] = '\0';
            /* name */
            if (!fgets(rtmp.ingrs[j].name, sizeof(rtmp.ingrs[j].name), f)) { fclose(f); return -1; }
            rtmp.ingrs[j].name[strcspn(rtmp.ingrs[j].name, "\n")] = '\0';
        }
        /* base_servings */
        if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }
        rtmp.base_servings = (int)strtol(line, NULL, 10);
        /* time */
        if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }
        rtmp.time_minutes = (int)strtol(line, NULL, 10);
        /* short_desc */
        if (!fgets(rtmp.short_desc, sizeof(rtmp.short_desc), f)) { fclose(f); return -1; }
        rtmp.short_desc[strcspn(rtmp.short_desc, "\n")] = '\0';
        /* steps */
        if (!fgets(rtmp.steps, sizeof(rtmp.steps), f)) { fclose(f); return -1; }
        rtmp.steps[strcspn(rtmp.steps, "\n")] = '\0';

        /* store into global array */
        recipes[recipe_count++] = rtmp;
    }
    fclose(f);
    return 0;
}

/* ---------------- Main menu ---------------- */

void printMainMenu(void) {
    printf("\n==== Recipe Book Menu ====\n");
    printf("1. Add new recipe\n");
    printf("2. List recipes (alphabetical A->Z)\n");
    printf("3. List recipes (by time ascending)\n");
    printf("4. View recipe (and scale ingredients)\n");
    printf("5. Delete recipe\n");
    printf("6. Save to file\n");
    printf("7. Load from file (reload)\n");
    printf("0. Exit\n");
}

int main(void) {
    /* initialize globals (not strictly necessary for static array but safe) */
    recipe_count = 0;
    /* try to load existing DB at start (silent if file absent) */
    loadFromFile("recipes.txt");

    printf("Welcome to Recipe Book (max %d recipes).\n", MAX_RECIPES);
    while (1) {
        printMainMenu();
        int choice = readInt("Enter your choice: ", 0, 9);
        switch (choice) {
            case 1: addRecipe(); break;
            case 2: {
                int order[MAX_RECIPES];
                prepareOrderByName(order, recipe_count);
                listRecipesByOrder(order, recipe_count);
                break;
            }
            case 3: {
                int order[MAX_RECIPES];
                prepareOrderByTime(order, recipe_count);
                listRecipesByOrder(order, recipe_count);
                break;
            }
            case 4: viewRecipe(); break;
            case 5: deleteRecipe(); break;
            case 6:
                if (saveToFile("recipes.txt") == 0) printf("Saved to recipes.txt\n");
                else printf("Save failed.\n");
                break;
            case 7:
                if (loadFromFile("recipes.txt") == 0) printf("Loaded recipes from file.\n");
                else printf("Load failed or file not present.\n");
                break;
            case 0:
                /* Save automatically on exit */
                if (saveToFile("recipes.txt") == 0) printf("Saved to recipes.txt\n");
                printf("Goodbye!\n");
                return 0;
            default: printf("Unknown choice.\n"); break;
        }
    }

    return 0;
}
