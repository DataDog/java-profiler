---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 19:44:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 9 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 12 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (2 unique values: 42-47 cores)</summary>

```
1796776728 42
1796776733 42
1796776738 42
1796776743 42
1796776748 42
1796776753 42
1796776758 42
1796776763 42
1796776768 42
1796776773 47
1796776778 47
1796776783 47
1796776788 47
1796776793 42
1796776798 42
1796776803 42
1796776808 42
1796776813 42
1796776818 42
1796776823 42
```
</details>

---

