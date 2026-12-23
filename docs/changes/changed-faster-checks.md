GitHub's checks finish sooner on a pull request, and every check still runs. The memory checks reuse the
files main already compiled, when nothing that goes into them has changed, and two jobs run half each of
the script tests.
