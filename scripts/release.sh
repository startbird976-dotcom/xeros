#!/data/data/com.termux/files/usr/bin/bash
set -Eeuo pipefail

SOURCE="$HOME/XEROS-0.3.1-sha256"
REPO="$HOME/xeros-apt"
ARCH="aarch64"
SUITE="stable"
COMPONENT="main"
KEY="XEROS APT Repository"
VERSION="${1:-}"

fail() {
    echo "[ERROR] $*" >&2
    exit 1
}

[[ -n "$VERSION" ]] || fail "Usage: ./scripts/release.sh VERSION"

[[ "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[A-Za-z0-9.]+)?$ ]] ||
    fail "Invalid version format"

DEB="xeros_${VERSION}_${ARCH}.deb"
POOL="$REPO/pool/main/x/xeros"
DIST="$REPO/dists/$SUITE"
INDEX="$DIST/$COMPONENT/binary-$ARCH"

[[ -d "$SOURCE/.git" ]] || fail "Source Git repository missing"
[[ -d "$REPO/.git" ]] || fail "APT Git repository missing"
[[ -d "$HOME/.gnupg" ]] || fail "GPG directory missing"
[[ -f "$SOURCE/Makefile" ]] || fail "Makefile missing"

command -v go >/dev/null || fail "Go missing"
command -v clang++ >/dev/null || fail "clang++ missing"
command -v dpkg-deb >/dev/null || fail "dpkg-deb missing"
command -v dpkg-scanpackages >/dev/null || fail "dpkg-scanpackages missing"
command -v gpg >/dev/null || fail "GPG missing"

cd "$SOURCE"

[[ -z "$(git status --porcelain)" ]] ||
    fail "Source Git working tree is not clean"

[[ -z "$(git -C "$REPO" status --porcelain)" ]] ||
    fail "APT Git working tree is not clean"

git remote get-url origin >/dev/null ||
    fail "Source Git remote missing"

git -C "$REPO" remote get-url origin >/dev/null ||
    fail "APT Git remote missing"

git tag --list "v$VERSION" | grep -q . &&
    fail "Source tag v$VERSION already exists"

[[ ! -e "$POOL/$DEB" ]] ||
    fail "Package version already exists"

gpg --list-secret-keys "$KEY" >/dev/null 2>&1 ||
    fail "Signing secret key not available"

echo "================================"
echo "       XEROS RELEASE SYSTEM"
echo "================================"
echo "Version: $VERSION"
echo "Arch: $ARCH"
echo

BACKUP="$(mktemp -d)"
STAGE="$(mktemp -d)"

SUCCESS=0
SOURCE_COMMITTED=0
APT_TOUCHED=0
APT_COMMITTED=0

cp cli/main.go "$BACKUP/main.go"
cp runtime/main.cpp "$BACKUP/main.cpp"
cp README.md "$BACKUP/README.md"
cp RELEASE_NOTES.md "$BACKUP/RELEASE_NOTES.md"

cleanup() {
    if [[ "$SOURCE_COMMITTED" != 1 ]]; then
        echo "[RECOVERY] Restoring source files..."
        cp "$BACKUP/main.go" "$SOURCE/cli/main.go"
        cp "$BACKUP/main.cpp" "$SOURCE/runtime/main.cpp"
        cp "$BACKUP/README.md" "$SOURCE/README.md"
        cp "$BACKUP/RELEASE_NOTES.md" "$SOURCE/RELEASE_NOTES.md"
    fi

    if [[ "$APT_TOUCHED" == 1 && "$APT_COMMITTED" != 1 ]]; then
        echo "[RECOVERY] Restoring APT repository..."

        git -C "$REPO" restore --worktree -- pool dists
        rm -f "$POOL/$DEB"
    fi

    rm -rf "$BACKUP" "$STAGE"
}

trap cleanup EXIT

echo "[1/8] Updating source version..."

sed -i -E \
    "s/const version = \"[^\"]+\"/const version = \"$VERSION\"/" \
    cli/main.go

sed -i -E \
    "s/XEROS [0-9]+\.[0-9]+\.[0-9]+(-[A-Za-z0-9.]+)?/XEROS $VERSION/g" \
    runtime/main.cpp

grep -Fq "const version = \"$VERSION\"" cli/main.go ||
    fail "Could not update Go version"

grep -Fq "XEROS $VERSION" runtime/main.cpp ||
    fail "Could not update C++ version"
sed -i \
    "1s/^# XEROS .*/# XEROS $VERSION — Source Release/" \
    README.md

sed -i \
    "1s/^# XEROS .*/# XEROS $VERSION Release Notes/" \
    RELEASE_NOTES.md

grep -Fq "# XEROS $VERSION" README.md ||
    fail "Could not update README version"

grep -Fq "# XEROS $VERSION" RELEASE_NOTES.md ||
    fail "Could not update release notes version"

echo "[2/8] Building..."
make clean
make all

echo "[VERSION CHECK] Checking built binaries..."

./build/xeros --version | grep -Fq "XEROS $VERSION" ||
    fail "CLI version mismatch"

./build/xeros-core --help | grep -Fq "XEROS $VERSION" ||
    fail "Runtime version mismatch"

echo "[VERSION CHECK] Both binaries match $VERSION"

echo "[3/8] Testing..."
make test

echo "[4/8] Preparing package..."

mkdir -p "$STAGE/DEBIAN"
mkdir -p "$STAGE/data/data/com.termux/files/usr/bin"
mkdir -p "$STAGE/data/data/com.termux/files/usr/share/doc/xeros"

install -m 755 build/xeros \
    "$STAGE/data/data/com.termux/files/usr/bin/xeros"

install -m 755 build/xeros-core \
    "$STAGE/data/data/com.termux/files/usr/bin/xeros-core"

install -m 644 README.md LICENSE RELEASE_NOTES.md \
    "$STAGE/data/data/com.termux/files/usr/share/doc/xeros/"

cat > "$STAGE/DEBIAN/control" <<CONTROL
Package: xeros
Version: $VERSION
Section: devel
Priority: optional
Architecture: $ARCH
Depends: libc++
Maintainer: XEROS Project
Description: XEROS programming language for Termux ARM64
 Command-line launcher and native runtime for XEROS.
CONTROL

chmod 755 "$STAGE/DEBIAN"
chmod 644 "$STAGE/DEBIAN/control"

PACKAGE_FILE="$BACKUP/$DEB"
dpkg-deb --build "$STAGE" "$PACKAGE_FILE"
dpkg-deb --info "$PACKAGE_FILE"

echo "[5/8] Updating APT repository..."

APT_TOUCHED=1
mkdir -p "$POOL" "$INDEX"
install -m 644 "$PACKAGE_FILE" "$POOL/$DEB"

 (cd "$REPO" && dpkg-scanpackages --arch "$ARCH" pool /dev/null) \
    > "$INDEX/Packages"

gzip -9fk "$INDEX/Packages"

echo "[6/8] Generating and signing metadata..."

{
    echo "Origin: XEROS"
    echo "Label: XEROS"
    echo "Suite: $SUITE"
    echo "Codename: $SUITE"
    echo "Architectures: $ARCH"
    echo "Components: $COMPONENT"
    echo "Description: XEROS packages for Termux ARM64"
    echo "Date: $(LC_ALL=C date -Ru)"
    echo "SHA256:"

    for FILE in \
        "$COMPONENT/binary-$ARCH/Packages" \
        "$COMPONENT/binary-$ARCH/Packages.gz"
    do
        HASH="$(sha256sum "$DIST/$FILE" | cut -d' ' -f1)"
        SIZE="$(wc -c < "$DIST/$FILE" | tr -d ' ')"
        printf " %s %s %s\n" "$HASH" "$SIZE" "$FILE"
    done
} > "$DIST/Release"

gpg --local-user "$KEY" --batch --yes \
    --clearsign \
    --output "$DIST/InRelease" \
    "$DIST/Release"

gpg --local-user "$KEY" --batch --yes \
    --armor --detach-sign \
    --output "$DIST/Release.gpg" \
    "$DIST/Release"

gpg --verify "$DIST/InRelease"
gpg --verify "$DIST/Release.gpg" "$DIST/Release"

grep -Fq "Version: $VERSION" "$INDEX/Packages" ||
    fail "APT package index version mismatch"

echo "[7/8] Publishing source repository..."

git add .gitignore README.md RELEASE_NOTES.md cli/main.go runtime/main.cpp scripts/release.sh
git commit -m "Prepare XEROS $VERSION release"
SOURCE_COMMITTED=1
git tag -a "v$VERSION" -m "XEROS $VERSION"
git push origin main
git push origin "v$VERSION"

echo "[8/8] Publishing APT repository..."

cd "$REPO"

git add pool dists
git commit -m "Release XEROS $VERSION"
APT_COMMITTED=1
git push origin main

SUCCESS=1

echo
echo "================================"
echo " XEROS RELEASE PUBLISHED"
echo "================================"
echo "Version: $VERSION"
echo "Package: $DEB"
echo "APT: https://startbird976-dotcom.github.io/xeros-apt/"
