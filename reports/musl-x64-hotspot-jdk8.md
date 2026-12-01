---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-01 11:37:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 3 |
| Sample Rate | 0.05/sec |
| Health Score | 3% |
| Threads | 3 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 46-74 cores)</summary>

```
1796142699 74
1796142704 74
1796142709 74
1796142714 74
1796142719 74
1796142724 57
1796142729 57
1796142734 57
1796142739 57
1796142744 57
1796142749 57
1796142754 57
1796142759 57
1796142764 57
1796142769 57
1796142774 57
1796142779 57
1796142784 57
1796142789 57
1796142794 57
```
</details>

---

