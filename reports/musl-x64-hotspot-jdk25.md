---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 10:49:12 EST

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
| CPU Cores (start) | 65 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 9 |
| Allocations | 47 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 4 |
| Sample Rate | 0.07/sec |
| Health Score | 4% |
| Threads | 4 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 64-66 cores)</summary>

```
1797003679 65
1797003684 65
1797003689 65
1797003694 65
1797003699 66
1797003704 66
1797003709 66
1797003714 66
1797003719 66
1797003724 66
1797003729 66
1797003734 66
1797003739 66
1797003744 64
1797003749 64
1797003754 64
1797003759 64
1797003764 64
1797003769 64
1797003774 64
```
</details>

---

