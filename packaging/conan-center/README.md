# Publishing libsolace

There are two places a release can go. Both are driven by [the release workflow](../../.github/workflows/release.yml),
which runs when a `vX.Y.Z` tag is pushed.

| Destination | How it works | Enabled by |
|-------------|--------------|------------|
| Your own Conan remote (Artifactory, a GitLab registry, …) | `conan upload` of the binaries built for every platform | `CONAN_REMOTE_URL` variable |
| [ConanCenter](https://conan.io/center/recipes/libsolace) | A pull request to [conan-io/conan-center-index](https://github.com/conan-io/conan-center-index). ConanCenter accepts no uploads: its own CI builds the binaries after the PR is merged | `CONAN_CENTER_PR` variable |

Every release first builds, tests and packages the library with `conan create` on Linux and macOS
(x86_64 and arm64, static and shared). A failure there stops the publishing steps.

## Contents of this directory

- `all/` is the ConanCenter recipe and its `test_package`. Unlike the [development recipe](../../conanfile.py), it downloads
  the release archive listed in `conandata.yml`, and it builds older releases too (0.3.x and 0.4.x still contain
  Conan 1 code that it patches out). Keep the two recipes' `package_info()` in step.
- `add_version.py` adds a release to a conan-center-index checkout. It copies `all/` over
  `recipes/libsolace/all`, downloads the archive to compute its sha256, and adds the version to `conandata.yml`
  and `config.yml`.

You can run the script yourself to prepare a PR without CI:

```bash
python packaging/conan-center/add_version.py --cci ../conan-center-index --recipe packaging/conan-center/all \
    --version 0.5.0 --url https://github.com/abbyssoul/libsolace/archive/v0.5.0.zip
conan create ../conan-center-index/recipes/libsolace/all --version 0.5.0 --build=missing
```

## One-time setup for ConanCenter pull requests

1. **ConanCenter access.** ConanCenter only builds PRs from approved contributors. If you have not opened a
   PR there before, request access by
   [opening an issue in conan-center-index](https://github.com/conan-io/conan-center-index/issues/new/choose)
   and wait for the approval.
2. **Fork** `conan-io/conan-center-index` into the account or organisation that owns this repository.
   The workflow pushes its `libsolace-X.Y.Z` branch to `<owner>/conan-center-index`.
3. **Token.** Create a fine-grained personal access token for the fork with *Contents: read and write* and
   *Pull requests: read and write*. A classic token with the `public_repo` scope also works. To open the PR against
   `conan-io/conan-center-index`, the token's owner must be the account that has ConanCenter access.
   Store it as the repository secret `CCI_TOKEN`.
4. **Switch it on.** Set the repository variable `CONAN_CENTER_PR` to `true`
   (*Settings → Secrets and variables → Actions → Variables*).

After that, pushing a tag such as `v0.5.0` opens `libsolace: add version 0.5.0`. Re-running the job for the same
tag force-pushes the branch again. A second PR is not opened while the first is still open.

ConanCenter reviewers may ask for changes. Make them in `all/` here first, so the next release starts from the
reviewed recipe.

## Optional: your own Conan remote

Set the variable `CONAN_REMOTE_URL` to the remote's URL, and the secrets `CONAN_LOGIN_USERNAME` and
`CONAN_PASSWORD` (or an API token) to an account that can upload. Each packaging job then uploads its binary
together with the recipe. Consumers add the remote with `conan remote add solace <url>`.

## Releasing

```bash
git tag -a v0.5.0 -m "libsolace 0.5.0"
git push origin v0.5.0
```

The package version comes from the tag with its leading `v` removed. A build from an untagged checkout uses
`git describe`.
