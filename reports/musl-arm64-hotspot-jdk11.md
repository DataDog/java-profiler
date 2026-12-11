---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 04:24:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 33 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 11 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 10 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 33-41 cores)</summary>

```
1796980739 33
1796980744 33
1796980749 38
1796980754 38
1796980759 38
1796980764 38
1796980769 38
1796980774 33
1796980779 33
1796980785 33
1796980790 33
1796980795 33
1796980800 33
1796980805 33
1796980810 33
1796980815 41
1796980820 41
1796980825 41
1796980830 41
1796980835 41
```
</details>

---

