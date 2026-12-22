---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 09:40:40 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 39 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 39-59 cores)</summary>

```
1797950253 39
1797950258 39
1797950263 39
1797950268 39
1797950273 39
1797950278 39
1797950283 39
1797950288 39
1797950293 39
1797950298 39
1797950303 39
1797950308 39
1797950313 39
1797950318 39
1797950323 39
1797950328 39
1797950333 39
1797950338 39
1797950343 39
1797950348 47
```
</details>

---

