---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 12:10:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 58 |
| Sample Rate | 0.97/sec |
| Health Score | 61% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 57-64 cores)</summary>

```
1797008713 62
1797008718 62
1797008723 62
1797008728 62
1797008733 62
1797008738 62
1797008743 62
1797008748 64
1797008753 64
1797008758 64
1797008763 64
1797008768 64
1797008773 64
1797008778 64
1797008783 64
1797008788 59
1797008793 59
1797008798 57
1797008803 57
1797008808 57
```
</details>

---

