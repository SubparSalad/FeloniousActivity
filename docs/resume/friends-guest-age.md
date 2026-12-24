# Friend stuck after the age question

Status: fixed, reviewed once, pull request 455 open; merges when checks are green.
Decisions: the fix stays in web/friends/member.js; the room's clock walks a late friend in.
Done: reproduced by touch, failing tests in friends.test.mjs, fix, review findings fixed, bug page.
Open questions: none.
Next 3 actions: merge when green; mark the thread resolved; nothing else.
Risks: the age question is off (online.js), so this only shows once the website turns it on.
