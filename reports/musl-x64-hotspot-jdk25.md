---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 12:01:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 76 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 11 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 65-76 cores)</summary>

```
1797267358 76
1797267363 76
1797267368 76
1797267373 76
1797267378 69
1797267383 69
1797267388 69
1797267393 69
1797267398 69
1797267403 69
1797267408 69
1797267413 67
1797267418 67
1797267423 67
1797267428 67
1797267433 67
1797267438 67
1797267443 67
1797267448 67
1797267453 67
```
</details>

---

