#if 0
if [[ ! -f ./nob ]]
then
echo "Bootrap: nob is not present"
cc -o nob nob.c;
fi
exec ./nob "$@"
exit 0
#endif

#define BUILD_EXCLUDE_CLI
#include "BuildDependencies/build_dependencies.h"
#include "BuildDependencies/user/user.h"

typedef struct CCliUserArgs
{
    bool help;
    bool verbose;
    bool lsp;
    bool build;
    bool clean;
    bool clean_all;
    bool copy_on_root;
}CliArgs;

static inline bool cli_parse(CliArgs* args, int argc, char** argv);

int main(int argc, char **argv)
{
    GO_REBUILD_URSELF(argc, argv);

    CliArgs args = {0};
    Procs procs = {0};

    if ( !cli_parse(&args, argc, argv) )
    {
        return 1;
    }

    if ( args.build )
    {
        Procs* p_procs = !args.lsp ? &procs : NULL;

        if ( !f_build_wamr(args.verbose, p_procs, args.lsp) )
        {
            return 1;
        }
        if ( !f_compile_vi_interrupt(PROJECT_ROOT"/src/virtual_interrupt", p_procs, args.lsp) )
        {
            return 1;
        }
        if ( !args.lsp ) procs_flush(&procs);

        if ( !f_link_vi_interrupt(args.lsp) ) return 1;
    }

    if ( args.copy_on_root )
    {
        if ( !copy_file(BUILD_DIR"/vi/"VI_LIB_NAME, VI_LIB_NAME) )
        {
            return 1;
        }
    }

    if ( args.clean )
    {
        if ( file_exists(BUILD_DIR) )                       clear_dir(BUILD_DIR);
        if ( file_exists(PROJECT_ROOT"/.cache") )           clear_dir(PROJECT_ROOT"/.cache");
        if ( file_exists(DEPENDENCY_LOCAL_PROGRAMS_DB) )    clear_dir(DEPENDENCY_LOCAL_PROGRAMS_DB);

        if ( file_exists(VI_LIB_NAME) ) delete_file(VI_LIB_NAME);

        if ( file_exists(PROJECT_ROOT"/compile_commands.json") )
        {
            delete_file(PROJECT_ROOT"/compile_commands.json");
        }

    }

    if ( args.clean_all )
    {
        const char* old_name = temp_sprintf("%s.old", argv[0]);
        if ( file_exists(old_name) ) delete_file(old_name);
        delete_file(argv[0]);
    }


    return 0;
}

#define CCLI_IMPLEMENTATION
#include "BuildDependencies/c_cli.h"

CCLI_PARSER_DECLARE(lsp);
CCLI_PARSER_DECLARE(build);
CCLI_PARSER_DECLARE(copy_on_root);
CCLI_PARSER_DECLARE(clean);
CCLI_PARSER_DECLARE(clean_all);

static const CCliArgDef cli_defs[] =
{
    //--lsp, -lsp
    {
        .f_long = CCLI_LONG_FLAG(lsp),
        .f_short = CCLI_SHORT_FLAG(lsp),
        .f_args = CCLI_NO_ARG,
        .f_description = "configure the lsp",
        .f_parser = CCLI_PARSER_NAME(lsp),
    },

    //--build, -build
    {
        .f_long = CCLI_LONG_FLAG(build),
        .f_short = CCLI_SHORT_FLAG(b),
        .f_args = CCLI_NO_ARG,
        .f_description = "build the library",
        .f_parser = CCLI_PARSER_NAME(build),
    },

    //--copy_on_root, -copy_on_root
    {
        .f_long = CCLI_LONG_FLAG(copy_on_root),
        .f_short = CCLI_SHORT_FLAG(copy_on_root),
        .f_args = CCLI_NO_ARG,
        .f_description = "copy the lib on root project after building",
        .f_parser = CCLI_PARSER_NAME(copy_on_root),
    },

    //--clean, -c
    {
        .f_long = CCLI_LONG_FLAG(clean),
        .f_short = CCLI_SHORT_FLAG(c),
        .f_args = CCLI_NO_ARG,
        .f_description = "clean the project",
        .f_parser = CCLI_PARSER_NAME(clean),
    },

    //--clean-all, -call
    {
        .f_long = CCLI_LONG_FLAG(clean-all),
        .f_short = CCLI_SHORT_FLAG(call),
        .f_args = CCLI_NO_ARG,
        .f_description = "clean the project, also nob nob.old",
        .f_parser = CCLI_PARSER_NAME(clean_all),
    },

};

static void cli_default(CliArgs* args)
{
    args->lsp = false;
    args->verbose = false;
    args->help = false;
    args->clean = false;
    args->clean_all = false;

    args->build = true;
    args->copy_on_root = true;
}

static inline bool cli_parse(CliArgs* args, int argc, char** argv)
{
    return c_cli_parse(cli_defs, CCLI_ARRAYSIZE(cli_defs), args, argc, argv, cli_default)       ;
}

CCLI_PARSER_DECLARE_FULL(lsp, args, ctx)
{
    args->build = true;
    args->lsp = true;
    (void) ctx;
    return CCliActionOK;
}

CCLI_PARSER_DECLARE_FULL(build, args, ctx)
{
    args->build = true;
    (void) ctx;
    return CCliActionOK;
}

CCLI_PARSER_DECLARE_FULL(copy_on_root, args, ctx)
{
    args->build = true;
    args->copy_on_root = true;
    (void) ctx;
    return CCliActionOK;
}

CCLI_PARSER_DECLARE_FULL(clean, args, ctx)
{
    args->clean = true;
    (void) ctx;
    return CCliActionOK;
}

CCLI_PARSER_DECLARE_FULL(clean_all, args, ctx)
{
    args->clean = true;
    (void) ctx;
    args->clean_all = true;
    return CCliActionOK;
}

#include "BuildDependencies/implementation.h"
