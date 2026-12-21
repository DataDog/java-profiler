---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-21 06:50:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 206 |
| Sample Rate | 3.43/sec |
| Health Score | 214% |
| Threads | 9 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 7 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (2 unique values: 32-64 cores)</summary>

```
1797853564 64
1797853569 64
1797853574 64
1797853579 64
1797853584 64
1797853589 64
1797853594 64
1797853599 64
1797853604 64
1797853609 64
1797853614 64
1797853619 32
1797853624 32
1797853629 32
1797853634 32
1797853639 32
1797853644 32
1797853649 32
1797853654 32
1797853659 32
```
</details>

---

