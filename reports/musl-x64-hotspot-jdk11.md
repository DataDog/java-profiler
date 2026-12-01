---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-01 11:37:23 EST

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
| CPU Cores (start) | 86 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 9 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 8 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (5 unique values: 65-86 cores)</summary>

```
1796142699 86
1796142704 86
1796142709 86
1796142714 74
1796142719 74
1796142724 74
1796142729 74
1796142734 74
1796142739 74
1796142744 74
1796142749 74
1796142754 74
1796142759 74
1796142764 76
1796142769 76
1796142774 84
1796142779 84
1796142784 84
1796142789 84
1796142794 84
```
</details>

---

