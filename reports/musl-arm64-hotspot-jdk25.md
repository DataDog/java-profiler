---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 07:47:46 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 11 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1796906644 30
1796906649 30
1796906654 30
1796906659 30
1796906664 30
1796906669 30
1796906674 30
1796906679 30
1796906684 30
1796906689 30
1796906694 30
1796906699 30
1796906704 30
1796906709 30
1796906714 30
1796906719 30
1796906724 30
1796906730 30
1796906735 30
1796906740 30
```
</details>

---

