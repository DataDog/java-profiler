---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 05:57:45 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 12 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 11 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (2 unique values: 44-46 cores)</summary>

```
1796986388 46
1796986393 46
1796986398 46
1796986403 46
1796986408 46
1796986413 46
1796986418 46
1796986423 46
1796986428 46
1796986433 46
1796986438 46
1796986443 46
1796986448 46
1796986453 46
1796986458 46
1796986463 44
1796986468 44
1796986473 44
1796986478 44
1796986483 44
```
</details>

---

