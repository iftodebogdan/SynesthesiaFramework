using System.IO;
using Sharpmake;

[module: Sharpmake.Include("SynesthesiaFramework.sharpmake.cs")]
[module: Sharpmake.Include(@"..\graphics\sharpmake\Synesthesia3DTests.sharpmake.cs")] // for Google Test

namespace Synesthesia
{
    [Sharpmake.Generate]
    public class SynesthesiaFrameworkTests : CommonProject
    {
        public SynesthesiaFrameworkTests() : base("SynesthesiaFrameworkTests", Folders.Framework)
        {
            SourceRootPath = Path.Combine(Folders.Framework, "tests");
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);
            conf.Output = Configuration.OutputType.Exe;
            conf.SolutionFolder = "Tests";
            conf.Options.Add(Options.Vc.Linker.SubSystem.Console);
            AddPrecompiledHeader(conf);
            conf.AddPrivateDependency<TestLibraries>(target);
            conf.AddPrivateDependency<SynesthesiaFramework>(target);
            Synesthesia3D.ConfigureProgram(conf);
        }
    }
}
