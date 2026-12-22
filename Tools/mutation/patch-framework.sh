#!/usr/bin/env bash
# In the scratch copy only: let the harness note which assertions ran and which failed.
F="$1/Tests/TestFramework.h"
python3 - "$F" <<'PY'
import sys
p=sys.argv[1]; s=open(p).read()
if 'MutNoteFail' not in s:
    s=s.replace('namespace SimTest\n{','void MutNoteFail(const char* File, int Line);\nvoid MutNoteSeen(const char* File, int Line);\nnamespace SimTest\n{',1)
    s=s.replace('++FailuresInCurrentTest();\n','++FailuresInCurrentTest();\n\t\tMutNoteFail(File, Line);\n',1)
    i=s.index('#define EXPECT_TRUE'); j=s.index('if (!(Condition))',i)
    s=s[:j]+'MutNoteSeen(__FILE__, __LINE__);                                       \\\n\t\t'+s[j:]
    open(p,'w').write(s)
PY
