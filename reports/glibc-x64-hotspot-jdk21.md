---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-02 06:08:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 89 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 9 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (2 unique values: 89-96 cores)</summary>

```
1796209432 89
1796209437 89
1796209442 89
1796209447 89
1796209452 89
1796209457 89
1796209462 89
1796209467 89
1796209472 89
1796209477 89
1796209482 89
1796209487 89
1796209492 89
1796209497 89
1796209502 89
1796209507 89
1796209512 89
1796209517 96
1796209522 96
1796209527 96
```
</details>

---

