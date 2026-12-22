---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 05:59:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 8 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 11 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 64-66 cores)</summary>

```
1797936714 66
1797936719 66
1797936724 66
1797936729 66
1797936734 66
1797936739 64
1797936744 64
1797936749 64
1797936754 64
1797936759 64
1797936764 64
1797936769 64
1797936774 64
1797936779 64
1797936785 64
1797936790 64
1797936795 64
1797936800 64
1797936805 64
1797936810 64
```
</details>

---

