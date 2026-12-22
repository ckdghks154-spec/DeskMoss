"""CODEOWNERS 를 읽어 바뀐 파일의 담당자(리뷰어) 목록을 출력한다.

GitHub Pro 없이 private 저장소에서 CODEOWNERS 자동 리뷰 요청을 대신하려고 쓴다.
규칙은 GitHub 와 같다: 파일마다 마지막으로 맞는 줄의 담당자가 이긴다.

사용: python3 tools/codeowners_reviewers.py <작성자아이디> < 바뀐파일목록
자체 검사: python3 -m doctest tools/codeowners_reviewers.py
"""
import fnmatch
import sys


def parse(text):
    """CODEOWNERS 본문 → [(패턴, [아이디...])]

    >>> parse("# 주석\\n*  @a\\n/src/econ.*  @a @b\\n")
    [('*', ['a']), ('/src/econ.*', ['a', 'b'])]
    """
    rules = []
    for line in text.splitlines():
        parts = line.split("#", 1)[0].split()
        if len(parts) >= 2:
            rules.append((parts[0], [o.lstrip("@") for o in parts[1:]]))
    return rules


def matches(pattern, path):
    """GitHub CODEOWNERS 패턴 중 이 저장소가 쓰는 형태(*, /경로, /디렉터리/)만 지원한다.

    >>> matches("*", "src/main.cpp")
    True
    >>> matches("/tests/", "tests/test_econ.cpp")
    True
    >>> matches("/tests/", "src/tests.cpp")
    False
    >>> matches("/src/econ.*", "src/econ.cpp")
    True
    >>> matches("/src/econ.*", "src/sub/econ.cpp")
    False
    >>> matches("/src/art*", "src/art_bake.cpp")
    True
    """
    # shortcut: '**'·앵커 없는 하위 경로 패턴은 미지원, CODEOWNERS 에 그런 줄이 생기면 확장
    if pattern == "*":
        return True
    anchored = pattern.lstrip("/")
    if anchored.endswith("/"):
        return path.startswith(anchored)
    return fnmatch.fnmatchcase(path, anchored) and path.count("/") == anchored.count("/")


def reviewers(rules, paths, author):
    """바뀐 파일들의 담당자 합집합에서 PR 작성자를 뺀 목록.

    >>> r = parse("*  @a\\n/src/shop.*  @c @a\\n/tests/  @a @b\\n")
    >>> reviewers(r, ["src/shop.cpp", "tests/t.cpp"], "a")
    ['b', 'c']
    >>> reviewers(r, ["README.md"], "a")
    []
    """
    found = set()
    for path in paths:
        owners = []
        for pattern, rule_owners in rules:
            if matches(pattern, path):
                owners = rule_owners
        found.update(owners)
    found.discard(author)
    return sorted(found)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("사용: codeowners_reviewers.py <작성자아이디> < 바뀐파일목록")
    with open(".github/CODEOWNERS", encoding="utf-8") as f:
        rules = parse(f.read())
    changed = [line.strip() for line in sys.stdin if line.strip()]
    print(",".join(reviewers(rules, changed, sys.argv[1])))
